#include "core/SensorManager.h"

#include "core/SensorLimits.h"
#include "core/TimeUtils.h"

namespace {

constexpr uint32_t kFloorReadyTimeoutMs = 500;
constexpr uint32_t kFloorRetryMs = 2000;
constexpr uint32_t kAirReadTimeoutMs = 50;

}  // namespace

SensorManager::SensorManager(ISensorBus& bus, uint64_t bootMs, SensorConfig config)
    : bus_(bus), config_(config), bootMs_(bootMs) {}

void SensorManager::update(uint64_t now) {
    // --- 1. PIR (прогрев с защёлкой + программный антидребезг) ---
    const bool pir = bus_.readPir();
    snapshot_.pirRaw = pir;

    if (!pirWarmedUp_ && argon::elapsedMs(now, bootMs_) >= config_.pirWarmupMs) {
        pirWarmedUp_ = true;
    }

    if (!pirInitialized_) {
        stablePir_ = pir;
        candidatePir_ = pir;
        pirChangedAtMs_ = now;
        pirInitialized_ = true;
    } else {
        if (pir != candidatePir_) {
            candidatePir_ = pir;
            pirChangedAtMs_ = now;
        }
        if (candidatePir_ != stablePir_ &&
            argon::elapsedMs(now, pirChangedAtMs_) >= config_.pirDebounceMs) {
            stablePir_ = candidatePir_;
            if (pirWarmedUp_) {
                if (stablePir_) {
                    snapshot_.lastMotionMs = now;
                    motionStarted_ = true;
                } else {
                    motionStopped_ = true;
                }
            }
        }
    }

    // --- 2. AM2320 (неблокирующий опрос) ---
    if (airState_ == AirState::Idle) {
        if (!airInitialized_ || argon::elapsedMs(now, lastAirMs_) >= config_.airIntervalMs) {
            bus_.startAirRead(now);
            airInitialized_ = true;
            lastAirMs_ = now;
            airState_ = AirState::Reading;
        }
    }
    if (airState_ == AirState::Reading) {
        float tempC = 0.0f;
        float humPct = 0.0f;
        const AirReadStatus status = bus_.pollAirRead(now, tempC, humPct);
        if (status == AirReadStatus::Ready) {
            snapshot_.airTempC = tempC;
            snapshot_.airHumPct = humPct;
            snapshot_.airValid = true;
            airState_ = AirState::Idle;
        } else if (status == AirReadStatus::Error ||
                   argon::elapsedMs(now, lastAirMs_) >= kAirReadTimeoutMs) {
            snapshot_.airValid = false;
            ++snapshot_.airErrorCount;
            airState_ = AirState::Idle;
        }
    }

    // --- 3. DS18B20 (асинхронное преобразование, троттлинг и допуск ретраев) ---
    if (floorState_ == FloorState::Idle) {
        const uint32_t interval = floorRetry_ ? kFloorRetryMs : config_.floorIntervalMs;
        if (!floorRequested_ || argon::elapsedMs(now, lastFloorRequestMs_) >= interval) {
            bus_.requestFloorConversion();
            floorRequested_ = true;
            lastFloorRequestMs_ = now;
            readyPolled_ = false;
            floorState_ = FloorState::Waiting;
        }
    } else {
        const uint64_t elapsed = argon::elapsedMs(now, lastFloorRequestMs_);
        if (elapsed < config_.floorConversionMs) {
            return;
        }
        // Ждём готовности, но опрашиваем шину не чаще floorReadyPollMs и не дольше таймаута.
        if (elapsed < static_cast<uint64_t>(config_.floorConversionMs) + kFloorReadyTimeoutMs) {
            if (readyPolled_ && argon::elapsedMs(now, lastReadyPollMs_) < config_.floorReadyPollMs) {
                return;
            }
            readyPolled_ = true;
            lastReadyPollMs_ = now;
            if (!bus_.isFloorConversionReady()) {
                return;
            }
        }

        const float tempC = bus_.readFloorTempC();
        snapshot_.floorLastReadC = tempC;
        if (argon::isValidFloorTemp(tempC)) {
            snapshot_.floorTempC = tempC;
            snapshot_.floorSampleMs = now;
            ++snapshot_.floorSampleSeq;
            snapshot_.floorValid = true;
            floorInvalidStreak_ = 0;
            floorRetry_ = false;
        } else {
            ++snapshot_.floorErrorCount;
            ++floorInvalidStreak_;
            floorRetry_ = true;
            const uint8_t maxStreak =
                config_.floorMaxInvalidStreak == 0 ? 1 : config_.floorMaxInvalidStreak;
            if (floorInvalidStreak_ >= maxStreak) {
                snapshot_.floorValid = false;
            }
        }
        floorState_ = FloorState::Idle;
        readyPolled_ = false;
    }
}

bool SensorManager::takeMotionStarted() {
    const bool value = motionStarted_;
    motionStarted_ = false;
    return value;
}

bool SensorManager::takeMotionStopped() {
    const bool value = motionStopped_;
    motionStopped_ = false;
    return value;
}

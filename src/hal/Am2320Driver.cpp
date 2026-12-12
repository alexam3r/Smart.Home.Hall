#include "hal/Am2320Driver.h"

#include <Wire.h>

#include "core/Am2320Protocol.h"
#include "core/TimeUtils.h"

namespace {

constexpr uint64_t kWakeWaitMs = 2;
constexpr uint64_t kReadWaitMs = 2;
constexpr uint8_t kFrameSize = 8;

}  // namespace

void Am2320Driver::start(uint64_t now) {
    // Спящий AM2320 намеренно отвечает NACK на импульс пробуждения, статус игнорируем.
    Wire.beginTransmission(am2320::kI2cAddress);
    (void)Wire.endTransmission();

    state_ = State::Waking;
    stepAtMs_ = now;
}

Am2320Status Am2320Driver::poll(uint64_t now, float& tempC, float& humPct) {
    switch (state_) {
        case State::Idle:
            return Am2320Status::Idle;

        case State::Waking: {
            if (argon::elapsedMs(now, stepAtMs_) < kWakeWaitMs) {
                return Am2320Status::Pending;
            }

            // Команда чтения 4 байт начиная с регистра 0x00 (влажность + температура).
            Wire.beginTransmission(am2320::kI2cAddress);
            Wire.write(am2320::kCmdReadReg);
            Wire.write(static_cast<uint8_t>(0x00));
            Wire.write(static_cast<uint8_t>(0x04));
            const uint8_t err = Wire.endTransmission();
            if (err != 0) {
                state_ = State::Idle;
                return Am2320Status::Error;
            }

            state_ = State::WaitingData;
            stepAtMs_ = now;
            return Am2320Status::Pending;
        }

        case State::WaitingData: {
            if (argon::elapsedMs(now, stepAtMs_) < kReadWaitMs) {
                return Am2320Status::Pending;
            }

            (void)Wire.requestFrom(am2320::kI2cAddress, kFrameSize);
            if (Wire.available() != kFrameSize) {
                while (Wire.available() > 0) {
                    (void)Wire.read();
                }
                state_ = State::Idle;
                return Am2320Status::Error;
            }

            uint8_t frame[kFrameSize];
            for (uint8_t i = 0; i < kFrameSize; ++i) {
                frame[i] = static_cast<uint8_t>(Wire.read());
            }

            state_ = State::Idle;
            return am2320::parseFrame(frame, tempC, humPct) ? Am2320Status::Ready
                                                            : Am2320Status::Error;
        }
    }

    state_ = State::Idle;
    return Am2320Status::Error;
}

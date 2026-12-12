#include "core/FloorThermostat.h"

#include <cmath>

#include "core/SensorLimits.h"
#include "core/TimeUtils.h"

FloorThermostat::FloorThermostat(IRelayOutput& relay, IFloorObserver& observer,
                                 FloorConfig config, uint64_t now)
    : relay_(relay),
      observer_(observer),
      config_(config),
      target_(config.defaultTargetC),
      lastActivityMs_(now) {}

void FloorThermostat::setMaster(bool on, uint64_t now) {
    lastActivityMs_ = now;
    if (master_ != on) {
        master_ = on;
        observer_.onMasterChanged(on);
    }
    recomputeHeat(now);
}

void FloorThermostat::setMotionMode(bool on, uint64_t now) {
    lastActivityMs_ = now;
    if (motionMode_ != on) {
        motionMode_ = on;
        observer_.onMotionModeChanged(on);
    }
    recomputeHeat(now);
}

bool FloorThermostat::setTarget(float targetC, uint64_t now) {
    if (!std::isfinite(targetC) || targetC < config_.minTargetC || targetC > config_.maxTargetC) {
        return false;
    }
    // Квантуем до десятых градуса для совпадения с публикацией в MQTT.
    const float quantized = std::round(targetC * 10.0f) / 10.0f;
    lastActivityMs_ = now;
    if (quantized != target_) {
        target_ = quantized;
        observer_.onTargetChanged(target_);
    }
    recomputeHeat(now);
    return true;
}

void FloorThermostat::onMotion(uint64_t now) {
    lastActivityMs_ = now;
    if (motionMode_ && !master_) {
        master_ = true;
        observer_.onMasterChanged(true);
    }
    recomputeHeat(now);
}

void FloorThermostat::onSample(float floorTempC, uint64_t now) {
    if (!argon::isValidFloorTemp(floorTempC)) {
        return;
    }
    floorTempC_ = floorTempC;
    hasSample_ = true;
    lastValidSampleMs_ = now;
    recomputeHeat(now);
}

void FloorThermostat::onSensorInvalid(uint64_t now) {
    hasSample_ = false;
    recomputeHeat(now);
}

void FloorThermostat::update(uint64_t now) {
    const uint64_t idle = argon::elapsedMs(now, lastActivityMs_);
    if (master_ && idle >= static_cast<uint64_t>(windowTimeoutMs())) {
        master_ = false;
        observer_.onMasterChanged(false);
    }
    recomputeHeat(now);
}

void FloorThermostat::recomputeHeat(uint64_t now) {
    bool next = heat_;

    const bool windowActive =
        argon::elapsedMs(now, lastActivityMs_) < static_cast<uint64_t>(windowTimeoutMs());
    const bool sampleFresh =
        hasSample_ &&
        argon::elapsedMs(now, lastValidSampleMs_) < static_cast<uint64_t>(config_.staleTimeoutMs);

    // Аварийная отсечка по предельной температуре пола действует безусловно.
    if (!master_ || !windowActive || !sampleFresh || floorTempC_ >= config_.hardMaxTempC) {
        next = false;
    } else if (floorTempC_ < target_ - config_.hysteresisC) {
        next = true;
    } else if (floorTempC_ > target_ + config_.hysteresisC) {
        next = false;
    }

    if (next != heat_) {
        heat_ = next;
        relay_.writeRelay(heat_);
        observer_.onHeatChanged(heat_);
    }
}

uint32_t FloorThermostat::windowTimeoutMs() const {
    return motionMode_ ? config_.motionTimeoutMs : config_.safetyTimeoutMs;
}

#include "core/FloorThermostat.h"

#include <cmath>

#include "core/SensorLimits.h"
#include "core/TimeUtils.h"

const char* thermalFaultName(ThermalFault fault) {
    switch (fault) {
        case ThermalFault::None:
            return "none";
        case ThermalFault::Overheat:
            return "overheat";
        case ThermalFault::SsrStuckOn:
            return "ssr_stuck_on";
        case ThermalFault::HeaterNoResponse:
            return "heater_no_response";
    }
    return "none";
}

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
        tpiDutyPct_ = 0;
    } else if (!config_.useTpi) {
        if (floorTempC_ < target_ - config_.hysteresisC) {
            next = true;
        } else if (floorTempC_ > target_ + config_.hysteresisC) {
            next = false;
        }
        tpiDutyPct_ = next ? 100 : 0;
    } else {
        // Пропорционально-временное регулирование (TPI / медленный ШИМ).
        const float pb = config_.tpiPropBandC > 0.1f ? config_.tpiPropBandC : 2.0f;
        const float low = target_ - pb * 0.5f;
        const float high = target_ + pb * 0.5f;
        uint8_t duty = 0;

        if (floorTempC_ <= low) {
            duty = 100;
            next = true;
        } else if (floorTempC_ >= high) {
            duty = 0;
            next = false;
        } else {
            const float ratio = (high - floorTempC_) / pb;
            duty = static_cast<uint8_t>(std::lround(ratio * 100.0f));

            if (!tpiWindowStarted_ ||
                argon::elapsedMs(now, tpiWindowStartMs_) >= config_.tpiWindowMs) {
                tpiWindowStartMs_ = now;
                tpiWindowStarted_ = true;
            }

            const uint64_t onTimeMs =
                (static_cast<uint64_t>(config_.tpiWindowMs) * duty) / 100ULL;
            if (onTimeMs < config_.tpiMinSwitchMs) {
                next = false;
            } else if (static_cast<uint64_t>(config_.tpiWindowMs) - onTimeMs <
                       config_.tpiMinSwitchMs) {
                next = true;
            } else {
                next = argon::elapsedMs(now, tpiWindowStartMs_) < onTimeMs;
            }
        }
        tpiDutyPct_ = duty;
    }

    const bool prevHeat = heat_;
    if (next != heat_) {
        heat_ = next;
        relay_.writeRelay(heat_);
        observer_.onHeatChanged(heat_);
    }

    // Детектор тепловых аномалий (по приоритетам: Overheat > SsrStuckOn > HeaterNoResponse).
    if (thermalFault_ == ThermalFault::Overheat && sampleFresh &&
        floorTempC_ < config_.hardMaxTempC - 1.0f) {
        thermalFault_ = ThermalFault::None;
        heatOffTempC_ = floorTempC_;
        hasHeatOffRef_ = true;
    }

    if (hasSample_ && floorTempC_ >= config_.hardMaxTempC) {
        thermalFault_ = ThermalFault::Overheat;
        fullHeatTracking_ = false;
        heatOffTempC_ = floorTempC_;
        hasHeatOffRef_ = true;
        return;
    }

    if (thermalFault_ == ThermalFault::Overheat) {
        fullHeatTracking_ = false;
        return;
    }

    if (sampleFresh) {
        // Приоритет 2: обнаружение залипания SSR во включённом состоянии.
        if (!heat_) {
            if (prevHeat || !hasHeatOffRef_) {
                heatOffTempC_ = floorTempC_;
                hasHeatOffRef_ = true;
            } else if (floorTempC_ > target_ + config_.hysteresisC + config_.runawayMarginC &&
                       floorTempC_ >= heatOffTempC_ + 0.5f) {
                thermalFault_ = ThermalFault::SsrStuckOn;
            } else if (thermalFault_ == ThermalFault::SsrStuckOn &&
                       floorTempC_ < target_ + config_.hysteresisC) {
                thermalFault_ = ThermalFault::None;
                heatOffTempC_ = floorTempC_;
            }
        } else {
            hasHeatOffRef_ = false;
            if (thermalFault_ == ThermalFault::SsrStuckOn &&
                floorTempC_ < target_ + config_.hysteresisC) {
                thermalFault_ = ThermalFault::None;
            }
        }

        // Приоритет 3: отсутствие отклика нагревателя при полной мощности.
        if (thermalFault_ != ThermalFault::SsrStuckOn) {
            if (heat_ && tpiDutyPct_ == 100) {
                if (!fullHeatTracking_) {
                    fullHeatTracking_ = true;
                    fullHeatStartMs_ = now;
                    fullHeatStartTempC_ = floorTempC_;
                } else if (floorTempC_ >= fullHeatStartTempC_ + config_.noHeatMinRiseC) {
                    if (thermalFault_ == ThermalFault::HeaterNoResponse) {
                        thermalFault_ = ThermalFault::None;
                    }
                    fullHeatStartMs_ = now;
                    fullHeatStartTempC_ = floorTempC_;
                } else if (argon::elapsedMs(now, fullHeatStartMs_) >= config_.noHeatTimeoutMs) {
                    if (thermalFault_ == ThermalFault::None) {
                        thermalFault_ = ThermalFault::HeaterNoResponse;
                    }
                }
            } else {
                fullHeatTracking_ = false;
                if (thermalFault_ == ThermalFault::HeaterNoResponse &&
                    (!master_ || !windowActive || floorTempC_ >= target_)) {
                    thermalFault_ = ThermalFault::None;
                }
            }
        } else {
            fullHeatTracking_ = false;
        }
    } else {
        fullHeatTracking_ = false;
        if (thermalFault_ == ThermalFault::HeaterNoResponse && (!master_ || !windowActive)) {
            thermalFault_ = ThermalFault::None;
        }
    }
}

uint32_t FloorThermostat::windowTimeoutMs() const {
    return motionMode_ ? config_.motionTimeoutMs : config_.safetyTimeoutMs;
}

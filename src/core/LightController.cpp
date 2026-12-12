#include "core/LightController.h"

#include <cmath>

#include "core/Cie1931.h"
#include "core/TimeUtils.h"

LightController::LightController(IPwmOutput& pwm, ILightObserver& observer,
                                 LightConfig config, uint64_t now)
    : pwm_(pwm),
      observer_(observer),
      config_(config),
      userBrightness_(config.defaultBrightness),
      fadeStartMs_(now),
      lastStepMs_(now),
      lastActivityMs_(now) {}

void LightController::setPower(bool on, uint64_t now) {
    lastActivityMs_ = now;

    if (on != on_) {
        on_ = on;
        observer_.onLightStateChanged(on);
    }

    if (!on) {
        userBrightness_ = config_.defaultBrightness;
        startFade(0.0f, now);
    } else {
        startFade(static_cast<float>(userBrightness_), now);
    }
}

void LightController::setBrightness(uint8_t percent, uint64_t now) {
    if (percent < 1) {
        percent = 1;
    } else if (percent > 100) {
        percent = 100;
    }

    userBrightness_ = percent;
    lastActivityMs_ = now;

    if (on_) {
        startFade(static_cast<float>(percent), now);
    }
}

void LightController::setMotionMode(bool on, uint64_t now) {
    lastActivityMs_ = now;
    if (motionMode_ != on) {
        motionMode_ = on;
        observer_.onMotionModeChanged(on);
    }
}

void LightController::onMotion(uint64_t now) {
    lastActivityMs_ = now;
    if (motionMode_ && !on_) {
        setPower(true, now);
    }
}

void LightController::update(uint64_t now) {
    const uint64_t idle = argon::elapsedMs(now, lastActivityMs_);
    if (on_ && idle >= static_cast<uint64_t>(timeoutMs())) {
        applyAutoOff(now);
    }

    if (!fading_) {
        return;
    }

    if (now <= fadeStartMs_) {
        // Команда пришла из callback с более поздним временем, чем now в loop().
        // Нельзя трактовать это как «фейд завершён».
        return;
    }

    const uint64_t elapsed = now - fadeStartMs_;
    const float progress = activeFadeMs_ == 0
                               ? 1.0f
                               : static_cast<float>(elapsed) / static_cast<float>(activeFadeMs_);

    if (progress >= 1.0f) {
        current_ = target_;
        fading_ = false;
        pwm_.writeDuty(dutyFor(current_));
        observer_.onBrightnessSettled(userBrightness_);
        return;
    }

    current_ = start_ + (target_ - start_) * progress;

    if (argon::elapsedMs(now, lastStepMs_) >= static_cast<uint64_t>(config_.stepMs)) {
        pwm_.writeDuty(dutyFor(current_));
        lastStepMs_ = now;
    }
}

uint64_t LightController::secondsSinceActivity(uint64_t now) const {
    return argon::elapsedMs(now, lastActivityMs_) / 1000ULL;
}

void LightController::startFade(float target, uint64_t now) {
    if (fading_ && target_ == target) {
        return;
    }

    start_ = current_;
    target_ = target;
    fadeStartMs_ = now;
    lastStepMs_ = now;
    fading_ = current_ != target_;

    if (!fading_ || config_.fadeMs == 0) {
        activeFadeMs_ = 0;
        return;
    }

    // Пропорциональная длительность (как постоянная скорость в эталоне) с минимумом minFadeMs.
    const float delta = std::fabs(target_ - start_);
    const uint32_t scaled = static_cast<uint32_t>(
        std::lround(static_cast<float>(config_.fadeMs) * delta / 100.0f));
    activeFadeMs_ = scaled < config_.minFadeMs ? config_.minFadeMs : scaled;
}

void LightController::applyAutoOff(uint64_t now) {
    on_ = false;
    observer_.onLightStateChanged(false);
    // Как в легаси: авто-выключение сбрасывает пользовательскую яркость,
    // но не таймер бездействия (since_move_s продолжает расти).
    userBrightness_ = config_.defaultBrightness;
    startFade(0.0f, now);
}

uint16_t LightController::dutyFor(float percent) const {
    const uint16_t base = cie1931Interpolated(percent);
    if (config_.pwmMax == 1023) {
        return base;
    }
    return static_cast<uint16_t>((static_cast<uint32_t>(base) * config_.pwmMax) / 1023u);
}

uint32_t LightController::timeoutMs() const {
    return motionMode_ ? config_.motionTimeoutMs : config_.safetyTimeoutMs;
}

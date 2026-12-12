#include "hal/ArduinoPwm.h"

#include <Arduino.h>

#include "Config.h"

void ArduinoPwm::begin() {
    analogWriteFreq(cfg::PWM_FREQ_HZ);
    analogWriteRange(cfg::PWM_RANGE);
    pinMode(cfg::PIN_PWM_LED, OUTPUT);
    analogWrite(cfg::PIN_PWM_LED, 0);
    lastDuty_ = 0;
}

void ArduinoPwm::writeDuty(uint16_t duty) {
    const uint16_t clamped = duty > cfg::PWM_RANGE ? cfg::PWM_RANGE : duty;
    if (clamped == lastDuty_) {
        return;
    }
    lastDuty_ = clamped;
    analogWrite(cfg::PIN_PWM_LED, clamped);
}

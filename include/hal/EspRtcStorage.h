#pragma once

#include "core/RtcState.h"

// Хранилище состояния настроек в пользовательской RTC-памяти ESP8266 (переживает soft-reset / WDT).
class EspRtcStorage {
public:
    bool load(rtc_state::Settings& out, bool& watchdogReboot);
    bool save(const rtc_state::Settings& settings, bool watchdogReboot);
    void clear();
};

#include "hal/EspRtcStorage.h"

#include <Arduino.h>

bool EspRtcStorage::load(rtc_state::Settings& out, bool& watchdogReboot) {
    rtc_state::Packet pkt{};
    if (!ESP.rtcUserMemoryRead(0, reinterpret_cast<uint32_t*>(&pkt), sizeof(pkt))) {
        return false;
    }
    return rtc_state::unpack(pkt, out, watchdogReboot);
}

bool EspRtcStorage::save(const rtc_state::Settings& settings, bool watchdogReboot) {
    rtc_state::Packet pkt = rtc_state::pack(settings, watchdogReboot);
    return ESP.rtcUserMemoryWrite(0, reinterpret_cast<uint32_t*>(&pkt), sizeof(pkt));
}

void EspRtcStorage::clear() {
    rtc_state::Packet pkt{};
    ESP.rtcUserMemoryWrite(0, reinterpret_cast<uint32_t*>(&pkt), sizeof(pkt));
}

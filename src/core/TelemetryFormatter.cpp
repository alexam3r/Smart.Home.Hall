#include "core/TelemetryFormatter.h"

#include <cmath>
#include <cstdio>

namespace {

const char* onOff(bool value) {
    return value ? "ON" : "OFF";
}

// Форматирует uint64_t без зависимости от поддержки %llu в newlib-nano.
void formatU64(uint64_t value, char* buf, size_t size) {
    if (size == 0) {
        return;
    }
    char tmp[21];
    size_t len = 0;
    do {
        tmp[len++] = static_cast<char>('0' + (value % 10ULL));
        value /= 10ULL;
    } while (value > 0 && len < sizeof(tmp));

    size_t outIdx = 0;
    while (len > 0 && outIdx + 1 < size) {
        buf[outIdx++] = tmp[--len];
    }
    buf[outIdx] = '\0';
}

// Форматирует число с усечением до десятых; невалидные значения (NaN/Inf) -> "null".
void formatTenthsOrNull(bool valid, float value, char* buf, size_t size) {
    if (!valid || !std::isfinite(value) || value > 10000.0f || value < -10000.0f) {
        std::snprintf(buf, size, "null");
        return;
    }
    const int32_t tenths = static_cast<int32_t>(value * 10.0f);
    const bool neg = tenths < 0;
    const uint32_t absTenths = static_cast<uint32_t>(neg ? -tenths : tenths);
    std::snprintf(buf, size, "%s%lu.%lu", neg ? "-" : "",
                  static_cast<unsigned long>(absTenths / 10u),
                  static_cast<unsigned long>(absTenths % 10u));
}

}  // namespace

size_t formatTelemetry(const TelemetryData& data, char* out, size_t outSize) {
    if (out == nullptr || outSize == 0) {
        return 0;
    }

    char floorBuf[16];
    char airTempBuf[16];
    char airHumBuf[16];
    char sinceMoveBuf[24];
    char uptimeBuf[24];

    formatTenthsOrNull(data.floorValid, data.floorTempC, floorBuf, sizeof(floorBuf));
    formatTenthsOrNull(data.airValid, data.airTempC, airTempBuf, sizeof(airTempBuf));
    formatTenthsOrNull(data.airValid, data.airHumPct, airHumBuf, sizeof(airHumBuf));
    formatU64(data.sinceMoveS, sinceMoveBuf, sizeof(sinceMoveBuf));
    formatU64(data.uptimeS, uptimeBuf, sizeof(uptimeBuf));

    // Строгий порядок ключей JSON для парсера Node-RED/MySQL (не менять!).
    const int written = std::snprintf(
        out, outSize,
        "{\"light_state\":\"%s\",\"light_move_state\":\"%s\",\"floor_state\":\"%s\","
        "\"floor_move_state\":\"%s\",\"floor_heat_state\":\"%s\",\"floor_temp\":%s,"
        "\"air_temp\":%s,\"air_hum\":%s,\"pir_raw\":%s,\"since_move_s\":%s,"
        "\"uptime\":%s,\"heap\":%lu}",
        onOff(data.lightOn), onOff(data.lightMotionMode), onOff(data.floorMaster),
        onOff(data.floorMotionMode), onOff(data.floorHeat), floorBuf, airTempBuf, airHumBuf,
        data.pirRaw ? "true" : "false", sinceMoveBuf, uptimeBuf,
        static_cast<unsigned long>(data.heapBytes));

    if (written < 0) {
        out[0] = '\0';
        return 0;
    }
    const size_t n = static_cast<size_t>(written);
    return n < outSize ? n : (outSize - 1);
}

#include "core/DiagFormatter.h"

#include <cstdio>

namespace {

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

// Копирует строку в буфер, заменяя кавычки, обратный слэш и управляющие символы на '_'.
void sanitizeJsonString(const char* src, const char* fallback, char* buf, size_t size) {
    if (size == 0) {
        return;
    }
    const char* input = (src != nullptr) ? src : fallback;
    if (input == nullptr) {
        buf[0] = '\0';
        return;
    }

    size_t idx = 0;
    while (input[idx] != '\0' && idx + 1 < size) {
        const char ch = input[idx];
        const unsigned char uch = static_cast<unsigned char>(ch);
        if (ch == '"' || ch == '\\' || uch < 0x20 || uch == 0x7F) {
            buf[idx] = '_';
        } else {
            buf[idx] = ch;
        }
        ++idx;
    }
    buf[idx] = '\0';
}

}  // namespace

size_t formatDiag(const DiagData& data, char* out, size_t outSize) {
    if (out == nullptr || outSize == 0) {
        return 0;
    }

    char fwBuf[32];
    char resetBuf[64];
    char faultBuf[32];
    char uptimeBuf[24];

    sanitizeJsonString(data.fwVersion, "unknown", fwBuf, sizeof(fwBuf));
    sanitizeJsonString(data.resetReason, "unknown", resetBuf, sizeof(resetBuf));
    sanitizeJsonString(data.thermalFault, "none", faultBuf, sizeof(faultBuf));
    formatU64(data.uptimeS, uptimeBuf, sizeof(uptimeBuf));

    const int written = std::snprintf(
        out, outSize,
        "{\"fw\":\"%s\",\"reset_reason\":\"%s\",\"max_loop_us\":%lu,\"wifi_rssi\":%ld,"
        "\"mqtt_reconnects\":%lu,\"ds_err\":%lu,\"am_err\":%lu,\"tpi_duty\":%u,"
        "\"thermal_fault\":\"%s\",\"uptime_s\":%s,\"heap\":%lu}",
        fwBuf, resetBuf,
        static_cast<unsigned long>(data.maxLoopUs),
        static_cast<long>(data.wifiRssi),
        static_cast<unsigned long>(data.mqttReconnects),
        static_cast<unsigned long>(data.dsErrors),
        static_cast<unsigned long>(data.amErrors),
        static_cast<unsigned>(data.tpiDutyPct),
        faultBuf, uptimeBuf,
        static_cast<unsigned long>(data.heapBytes));

    if (written < 0) {
        out[0] = '\0';
        return 0;
    }
    const size_t n = static_cast<size_t>(written);
    return n < outSize ? n : (outSize - 1);
}

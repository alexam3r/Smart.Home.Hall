#pragma once

#include <cstddef>
#include <cstdint>

struct DiagData {
    const char* fwVersion;
    const char* resetReason;
    uint32_t maxLoopUs;
    int32_t wifiRssi;
    uint32_t mqttReconnects;
    uint32_t dsErrors;
    uint32_t amErrors;
    uint8_t tpiDutyPct;
    const char* thermalFault;
    uint64_t uptimeS;
    uint32_t heapBytes;
};

// Формирует компактный JSON диагностики с санитизацией строк. Возвращает длину строки.
size_t formatDiag(const DiagData& data, char* out, size_t outSize);

#pragma once

#include <cstddef>
#include <cstdint>

namespace rtc_state {

constexpr uint32_t kMagic = 0x4E454F4Eu;  // "NEON"

struct Settings {
    int16_t targetTempTenths;
    bool lightMotionMode;
    bool floorMotionMode;
};

struct Packet {
    uint32_t magic;
    int16_t targetTempTenths;
    uint8_t flags;
    uint8_t reserved;
    uint32_t crc32;
};

static_assert(sizeof(Packet) % 4 == 0, "ESP8266 RTC memory requires 4-byte alignment");

// Стандартный IEEE 802.3 CRC32 (полином 0xEDB88320, init 0xFFFFFFFF, final XOR 0xFFFFFFFF).
uint32_t computeCrc32(const uint8_t* data, size_t length);

// Упаковывает настройки и флаг перезагрузки по watchdog в пакет с контрольной суммой.
Packet pack(const Settings& settings, bool watchdogReboot);

// Проверяет магию, CRC32 и допустимый диапазон уставки; при успехе заполняет out и watchdogReboot.
bool unpack(const Packet& pkt, Settings& out, bool& watchdogReboot);

}  // namespace rtc_state

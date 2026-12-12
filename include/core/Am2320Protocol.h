#pragma once

#include <cstddef>
#include <cstdint>

namespace am2320 {

constexpr uint8_t kI2cAddress = 0x5C;
constexpr uint8_t kCmdReadReg = 0x03;

// Стандартный Modbus CRC-16 (init 0xFFFF, полином 0xA001, младшим битом вперёд).
uint16_t crc16(const uint8_t* data, size_t length);

// Разбирает 8-байтовый ответ AM2320, проверяет заголовок, CRC-16 и диапазоны значений.
bool parseFrame(const uint8_t frame[8], float& tempC, float& humPct);

}  // namespace am2320

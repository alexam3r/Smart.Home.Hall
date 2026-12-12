#include "core/Am2320Protocol.h"

#include "core/SensorLimits.h"

namespace am2320 {

uint16_t crc16(const uint8_t* data, size_t length) {
    uint16_t crc = 0xFFFFu;
    if (data == nullptr) {
        return crc;
    }

    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit) {
            if (crc & 0x0001u) {
                crc = static_cast<uint16_t>((crc >> 1) ^ 0xA001u);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

bool parseFrame(const uint8_t frame[8], float& tempC, float& humPct) {
    if (frame == nullptr) {
        return false;
    }

    // Ожидаем код функции чтения (0x03) и длину полезных данных 4 байта (0x04).
    if (frame[0] != kCmdReadReg || frame[1] != 0x04u) {
        return false;
    }

    // CRC-16 передаётся в кадре в порядке little-endian (младший байт первым).
    const uint16_t expectedCrc =
        static_cast<uint16_t>(frame[6]) | (static_cast<uint16_t>(frame[7]) << 8);
    if (crc16(frame, 6) != expectedCrc) {
        return false;
    }

    const uint16_t rawHum =
        (static_cast<uint16_t>(frame[2]) << 8) | static_cast<uint16_t>(frame[3]);
    const float hum = static_cast<float>(rawHum) / 10.0f;

    // Температура закодирована в формате sign-magnitude: бит 15 задаёт знак «минус».
    const uint16_t rawTemp =
        (static_cast<uint16_t>(frame[4]) << 8) | static_cast<uint16_t>(frame[5]);
    const int16_t signedTemp = (rawTemp & 0x8000u)
                                   ? static_cast<int16_t>(-static_cast<int16_t>(rawTemp & 0x7FFFu))
                                   : static_cast<int16_t>(rawTemp);
    const float temp = static_cast<float>(signedTemp) / 10.0f;

    if (!argon::isValidAirTemp(temp) || !argon::isValidAirHum(hum)) {
        return false;
    }

    tempC = temp;
    humPct = hum;
    return true;
}

}  // namespace am2320

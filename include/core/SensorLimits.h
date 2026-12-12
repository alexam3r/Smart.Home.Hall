#pragma once

#include <cmath>

namespace argon {

constexpr float kMinValidFloorTempC = 5.0f;
constexpr float kMaxValidFloorTempC = 100.0f;
constexpr float kMinValidAirTempC = -40.0f;
constexpr float kMaxValidAirTempC = 80.0f;
constexpr float kMinValidAirHumPct = 0.0f;
constexpr float kMaxValidAirHumPct = 100.0f;

// DS18B20: -127 — нет устройства, 85 — незавершённое преобразование.
// Ниже 5 °C в жилом помещении считаем ошибкой датчика (решение владельца).
inline bool isValidFloorTemp(float tempC) {
    return std::isfinite(tempC) && tempC >= kMinValidFloorTempC &&
           tempC <= kMaxValidFloorTempC && tempC != 85.0f;
}

inline bool isValidAirTemp(float tempC) {
    return std::isfinite(tempC) && tempC >= kMinValidAirTempC && tempC <= kMaxValidAirTempC;
}

inline bool isValidAirHum(float humPct) {
    return std::isfinite(humPct) && humPct >= kMinValidAirHumPct && humPct <= kMaxValidAirHumPct;
}

}  // namespace argon

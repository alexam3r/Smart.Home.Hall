#pragma once

#include <cstdint>

// Пины Wemos D1 Mini в номерах GPIO (не менять).
namespace cfg {

constexpr uint8_t PIN_SCL = 5;          // D1
constexpr uint8_t PIN_SDA = 4;          // D2
constexpr uint8_t PIN_DS18B20 = 14;     // D5
constexpr uint8_t PIN_PIR = 12;         // D6
constexpr uint8_t PIN_PWM_LED = 13;     // D7
constexpr uint8_t PIN_SSR_FLOOR = 15;   // D8

constexpr uint32_t PWM_FREQ_HZ = 4000;
constexpr uint16_t PWM_RANGE = 1023;

constexpr uint32_t LIGHT_FADE_MS = 2000;
constexpr uint32_t LIGHT_MIN_FADE_MS = 150;
constexpr uint32_t LIGHT_STEP_MS = 20;
constexpr uint32_t LIGHT_PIR_TIMEOUT_MS = 60000;
constexpr uint32_t LIGHT_SAFETY_TIMEOUT_MS = 3600000;
constexpr uint8_t LIGHT_DEFAULT_BRIGHTNESS = 100;

constexpr uint32_t FLOOR_MOTION_TIMEOUT_MS = 3600000;
constexpr uint32_t FLOOR_SAFETY_TIMEOUT_MS = 43200000;
constexpr uint32_t FLOOR_STALE_TIMEOUT_MS = 90000;
constexpr float FLOOR_HYSTERESIS_C = 0.5f;
constexpr float FLOOR_DEFAULT_TARGET_C = 30.0f;
constexpr float FLOOR_MIN_TARGET_C = 25.0f;
constexpr float FLOOR_MAX_TARGET_C = 35.0f;
constexpr float FLOOR_HARD_MAX_TEMP_C = 42.0f;

constexpr bool FLOOR_USE_TPI = true;
constexpr uint32_t FLOOR_TPI_WINDOW_MS = 300000;      // 5 минут
constexpr uint32_t FLOOR_TPI_MIN_SWITCH_MS = 15000;   // 15 секунд
constexpr float FLOOR_TPI_PROP_BAND_C = 2.0f;         // полоса регулирования ±1 °C
constexpr float FLOOR_RUNAWAY_MARGIN_C = 1.5f;
constexpr uint32_t FLOOR_NO_HEAT_TIMEOUT_MS = 1500000;  // 25 минут
constexpr float FLOOR_NO_HEAT_MIN_RISE_C = 0.2f;

constexpr uint32_t PIR_WARMUP_MS = 10000;
constexpr uint32_t PIR_DEBOUNCE_MS = 60;
constexpr uint32_t FLOOR_INTERVAL_MS = 30000;
constexpr uint32_t FLOOR_CONVERSION_MS = 850;  // 750 по даташиту + запас
constexpr uint32_t FLOOR_READY_POLL_MS = 25;
constexpr uint8_t FLOOR_MAX_INVALID_STREAK = 3;
constexpr uint32_t AIR_INTERVAL_MS = 15000;
constexpr uint32_t TELEMETRY_INTERVAL_MS = 10000;
constexpr uint32_t DIAG_INTERVAL_MS = 60000;
constexpr uint32_t SENSOR_LOG_INTERVAL_MS = 5000;

constexpr uint16_t MQTT_PORT = 1883;
constexpr uint16_t MQTT_SOCKET_TIMEOUT_S = 2;
constexpr uint32_t MQTT_RETRY_MS = 5000;
constexpr uint32_t WIFI_RECONNECT_MS = 25000;
constexpr uint32_t MQTT_LOST_REBOOT_MS = 300000;
inline constexpr char MQTT_CLIENT_ID[] = "ESP8266_Smart_Hall";
inline constexpr char WIFI_HOSTNAME[] = "Smart.Hall";
inline constexpr char FW_VERSION[] = "neon-1.0.0";
inline constexpr char OTA_HOSTNAME[] = "hall-esp8266";
constexpr uint16_t TELEMETRY_BUFFER_SIZE = 512;

}  // namespace cfg

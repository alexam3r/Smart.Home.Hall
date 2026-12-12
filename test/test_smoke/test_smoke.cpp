#include <unity.h>

#include "Config.h"
#include "MqttTopics.h"

void test_config_constants() {
    TEST_ASSERT_EQUAL_UINT8(13, cfg::PIN_PWM_LED);
    TEST_ASSERT_EQUAL_UINT8(15, cfg::PIN_SSR_FLOOR);
    TEST_ASSERT_EQUAL_UINT16(1023, cfg::PWM_RANGE);
    TEST_ASSERT_EQUAL_UINT32(30000, cfg::FLOOR_INTERVAL_MS);
    TEST_ASSERT_EQUAL_UINT32(10000, cfg::PIR_WARMUP_MS);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 25.0f, cfg::FLOOR_MIN_TARGET_C);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 35.0f, cfg::FLOOR_MAX_TARGET_C);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 42.0f, cfg::FLOOR_HARD_MAX_TEMP_C);
    TEST_ASSERT_EQUAL_UINT16(2, cfg::MQTT_SOCKET_TIMEOUT_S);
    TEST_ASSERT_EQUAL_STRING("ESP8266_Smart_Hall", cfg::MQTT_CLIENT_ID);
    TEST_ASSERT_EQUAL_STRING("Smart.Hall", cfg::WIFI_HOSTNAME);
}

void test_mqtt_topics() {
    TEST_ASSERT_EQUAL_STRING("home/hall/light/light", mqtt::LIGHT_CMD);
    TEST_ASSERT_EQUAL_STRING("home/hall/floor/targetTemp", mqtt::FLOOR_TARGET_CMD);
    TEST_ASSERT_EQUAL_STRING("home/hall/floor/targetTemp_state", mqtt::FLOOR_TARGET_STATE);
    TEST_ASSERT_EQUAL_STRING("home/hall/availability", mqtt::AVAILABILITY);
    TEST_ASSERT_EQUAL_STRING("home/hall/state", mqtt::TELEMETRY_STATE);
    TEST_ASSERT_EQUAL_STRING("home/hall/diag", mqtt::DIAG_STATE);
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_config_constants);
    RUN_TEST(test_mqtt_topics);
    return UNITY_END();
}

#include <unity.h>

#include <cstddef>
#include <cstring>

#include "core/DiagFormatter.h"

void test_full_diag_json_formatting() {
    DiagData data{};
    data.fwVersion = "neon-1.0.0";
    data.resetReason = "Power On";
    data.maxLoopUs = 4120;
    data.wifiRssi = -62;
    data.mqttReconnects = 3;
    data.dsErrors = 1;
    data.amErrors = 2;
    data.tpiDutyPct = 75;
    data.thermalFault = "none";
    data.uptimeS = 5000000ULL;
    data.heapBytes = 29456;

    char buffer[512];
    const size_t length = formatDiag(data, buffer, sizeof(buffer));

    const char* expected =
        "{\"fw\":\"neon-1.0.0\",\"reset_reason\":\"Power On\",\"max_loop_us\":4120,"
        "\"wifi_rssi\":-62,\"mqtt_reconnects\":3,\"ds_err\":1,\"am_err\":2,"
        "\"tpi_duty\":75,\"thermal_fault\":\"none\",\"uptime_s\":5000000,\"heap\":29456}";

    TEST_ASSERT_EQUAL_STRING(expected, buffer);
    TEST_ASSERT_EQUAL_UINT32(static_cast<uint32_t>(std::strlen(expected)),
                             static_cast<uint32_t>(length));
}

void test_nullptr_strings_fallback_cleanly() {
    DiagData data{};
    data.fwVersion = nullptr;
    data.resetReason = nullptr;
    data.thermalFault = nullptr;
    data.wifiRssi = -85;
    data.uptimeS = 0;

    char buffer[512];
    const size_t length = formatDiag(data, buffer, sizeof(buffer));

    TEST_ASSERT_EQUAL_STRING(
        "{\"fw\":\"unknown\",\"reset_reason\":\"unknown\",\"max_loop_us\":0,"
        "\"wifi_rssi\":-85,\"mqtt_reconnects\":0,\"ds_err\":0,\"am_err\":0,"
        "\"tpi_duty\":0,\"thermal_fault\":\"none\",\"uptime_s\":0,\"heap\":0}",
        buffer);
    TEST_ASSERT_TRUE(length > 0);
}

void test_reset_reason_sanitizes_quotes_backslashes_and_control_chars() {
    DiagData data{};
    data.fwVersion = "neon-1.0.0";
    data.resetReason = "Soft\"Watch\\dog\n\r\t!";
    data.thermalFault = "overheat";
    data.uptimeS = 120;

    char buffer[512];
    formatDiag(data, buffer, sizeof(buffer));

    TEST_ASSERT_EQUAL_STRING(
        "{\"fw\":\"neon-1.0.0\",\"reset_reason\":\"Soft_Watch_dog___!\","
        "\"max_loop_us\":0,\"wifi_rssi\":0,\"mqtt_reconnects\":0,\"ds_err\":0,"
        "\"am_err\":0,\"tpi_duty\":0,\"thermal_fault\":\"overheat\","
        "\"uptime_s\":120,\"heap\":0}",
        buffer);
}

void test_invalid_output_buffer_is_safe() {
    DiagData data{};
    TEST_ASSERT_EQUAL_UINT32(0, static_cast<uint32_t>(formatDiag(data, nullptr, 64)));

    char small[4] = {'a', 'b', 'c', 'd'};
    TEST_ASSERT_EQUAL_UINT32(0, static_cast<uint32_t>(formatDiag(data, small, 0)));
    TEST_ASSERT_EQUAL_CHAR('a', small[0]);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_full_diag_json_formatting);
    RUN_TEST(test_nullptr_strings_fallback_cleanly);
    RUN_TEST(test_reset_reason_sanitizes_quotes_backslashes_and_control_chars);
    RUN_TEST(test_invalid_output_buffer_is_safe);
    return UNITY_END();
}

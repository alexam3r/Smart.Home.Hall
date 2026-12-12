#include <unity.h>

#include <cstdint>

#include "core/Am2320Protocol.h"

namespace {

void fillCrc(uint8_t frame[8]) {
    const uint16_t crc = am2320::crc16(frame, 6);
    frame[6] = static_cast<uint8_t>(crc & 0xFFu);
    frame[7] = static_cast<uint8_t>((crc >> 8) & 0xFFu);
}

void makeFrame(uint8_t cmd, uint8_t len, uint16_t rawHum, uint16_t rawTemp, uint8_t out[8]) {
    out[0] = cmd;
    out[1] = len;
    out[2] = static_cast<uint8_t>((rawHum >> 8) & 0xFFu);
    out[3] = static_cast<uint8_t>(rawHum & 0xFFu);
    out[4] = static_cast<uint8_t>((rawTemp >> 8) & 0xFFu);
    out[5] = static_cast<uint8_t>(rawTemp & 0xFFu);
    fillCrc(out);
}

void test_valid_positive_temp_and_humidity() {
    // 45.2% -> 452 (0x01C4), 22.5 °C -> 225 (0x00E1).
    // Независимо вычисленный Modbus CRC-16 для {0x03, 0x04, 0x01, 0xC4, 0x00, 0xE1}: 0xA171 -> {0x71, 0xA1}.
    const uint8_t frame[8] = {0x03, 0x04, 0x01, 0xC4, 0x00, 0xE1, 0x71, 0xA1};

    float tempC = 0.0f;
    float humPct = 0.0f;
    TEST_ASSERT_TRUE(am2320::parseFrame(frame, tempC, humPct));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 22.5f, tempC);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.2f, humPct);
}

void test_valid_negative_temperature() {
    // -5.3 °C в sign-magnitude: 0x8000 | 53 = 0x8035; влажность 60.0% -> 600 (0x0258).
    uint8_t frame[8];
    makeFrame(am2320::kCmdReadReg, 0x04, 600, 0x8035u, frame);

    float tempC = 0.0f;
    float humPct = 0.0f;
    TEST_ASSERT_TRUE(am2320::parseFrame(frame, tempC, humPct));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -5.3f, tempC);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 60.0f, humPct);
}

void test_bad_crc_returns_false() {
    uint8_t frame[8];
    makeFrame(am2320::kCmdReadReg, 0x04, 452, 225, frame);
    frame[7] ^= 0x01u;

    float tempC = 11.1f;
    float humPct = 22.2f;
    TEST_ASSERT_FALSE(am2320::parseFrame(frame, tempC, humPct));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.1f, tempC);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 22.2f, humPct);
}

void test_invalid_preamble_returns_false() {
    uint8_t badCmd[8];
    makeFrame(0x04, 0x04, 452, 225, badCmd);

    uint8_t badLen[8];
    makeFrame(am2320::kCmdReadReg, 0x02, 452, 225, badLen);

    float tempC = 0.0f;
    float humPct = 0.0f;
    TEST_ASSERT_FALSE(am2320::parseFrame(badCmd, tempC, humPct));
    TEST_ASSERT_FALSE(am2320::parseFrame(badLen, tempC, humPct));
}

void test_out_of_range_values_return_false() {
    uint8_t highHum[8];
    makeFrame(am2320::kCmdReadReg, 0x04, 1200, 225, highHum);  // 120.0%

    uint8_t highTemp[8];
    makeFrame(am2320::kCmdReadReg, 0x04, 500, 950, highTemp);  // 95.0 °C

    uint8_t lowTemp[8];
    makeFrame(am2320::kCmdReadReg, 0x04, 500, 0x81F4u, lowTemp);  // -50.0 °C

    float tempC = 0.0f;
    float humPct = 0.0f;
    TEST_ASSERT_FALSE(am2320::parseFrame(highHum, tempC, humPct));
    TEST_ASSERT_FALSE(am2320::parseFrame(highTemp, tempC, humPct));
    TEST_ASSERT_FALSE(am2320::parseFrame(lowTemp, tempC, humPct));
}

}  // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_valid_positive_temp_and_humidity);
    RUN_TEST(test_valid_negative_temperature);
    RUN_TEST(test_bad_crc_returns_false);
    RUN_TEST(test_invalid_preamble_returns_false);
    RUN_TEST(test_out_of_range_values_return_false);
    return UNITY_END();
}

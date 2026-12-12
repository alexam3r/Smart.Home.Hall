#include <unity.h>

#include <cstdint>

#include "core/RtcState.h"

namespace {

void test_crc32_standard_vector() {
    const uint8_t data[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    TEST_ASSERT_EQUAL_UINT32(0xCBF43926u, rtc_state::computeCrc32(data, sizeof(data)));
    TEST_ASSERT_EQUAL_UINT32(0x00000000u, rtc_state::computeCrc32(nullptr, 0));
}

void test_round_trip_pack_and_unpack() {
    const int16_t temps[] = {250, 305, 350};
    for (int16_t temp : temps) {
        for (int light = 0; light <= 1; ++light) {
            for (int floor = 0; floor <= 1; ++floor) {
                for (int wd = 0; wd <= 1; ++wd) {
                    const rtc_state::Settings input{
                        temp,
                        light != 0,
                        floor != 0,
                    };
                    const bool wdInput = (wd != 0);

                    const rtc_state::Packet pkt = rtc_state::pack(input, wdInput);
                    TEST_ASSERT_EQUAL_UINT32(rtc_state::kMagic, pkt.magic);
                    TEST_ASSERT_EQUAL_UINT8(0u, pkt.reserved);

                    rtc_state::Settings output{0, false, false};
                    bool wdOutput = !wdInput;
                    TEST_ASSERT_TRUE(rtc_state::unpack(pkt, output, wdOutput));
                    TEST_ASSERT_EQUAL_INT16(input.targetTempTenths, output.targetTempTenths);
                    TEST_ASSERT_EQUAL(input.lightMotionMode, output.lightMotionMode);
                    TEST_ASSERT_EQUAL(input.floorMotionMode, output.floorMotionMode);
                    TEST_ASSERT_EQUAL(wdInput, wdOutput);
                }
            }
        }
    }
}

void test_flags_bit_layout() {
    const rtc_state::Packet pktLight = rtc_state::pack({300, true, false}, false);
    TEST_ASSERT_EQUAL_UINT8(0x01u, pktLight.flags);

    const rtc_state::Packet pktFloor = rtc_state::pack({300, false, true}, false);
    TEST_ASSERT_EQUAL_UINT8(0x02u, pktFloor.flags);

    const rtc_state::Packet pktWatchdog = rtc_state::pack({300, false, false}, true);
    TEST_ASSERT_EQUAL_UINT8(0x04u, pktWatchdog.flags);
}

void test_corrupted_magic_returns_false() {
    rtc_state::Packet pkt = rtc_state::pack({305, true, true}, true);
    pkt.magic ^= 0x00000001u;

    rtc_state::Settings out{300, false, false};
    bool watchdog = false;
    TEST_ASSERT_FALSE(rtc_state::unpack(pkt, out, watchdog));
    TEST_ASSERT_EQUAL_INT16(300, out.targetTempTenths);
    TEST_ASSERT_FALSE(out.lightMotionMode);
    TEST_ASSERT_FALSE(out.floorMotionMode);
    TEST_ASSERT_FALSE(watchdog);
}

void test_bit_flip_in_payload_fails_crc() {
    {
        rtc_state::Packet pkt = rtc_state::pack({305, true, false}, false);
        pkt.targetTempTenths = static_cast<int16_t>(pkt.targetTempTenths ^ 1);
        rtc_state::Settings out{0, false, false};
        bool watchdog = true;
        TEST_ASSERT_FALSE(rtc_state::unpack(pkt, out, watchdog));
    }

    {
        rtc_state::Packet pkt = rtc_state::pack({305, true, false}, true);
        pkt.flags ^= 0x02u;
        rtc_state::Settings out{0, false, false};
        bool watchdog = false;
        TEST_ASSERT_FALSE(rtc_state::unpack(pkt, out, watchdog));
    }
}

void test_out_of_range_temperature_with_valid_crc_returns_false() {
    const int16_t invalidTemps[] = {249, 351, 500, -100};
    for (int16_t temp : invalidTemps) {
        const rtc_state::Packet pkt = rtc_state::pack({temp, true, true}, false);
        rtc_state::Settings out{300, false, false};
        bool watchdog = true;
        TEST_ASSERT_FALSE(rtc_state::unpack(pkt, out, watchdog));
    }
}

}  // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_crc32_standard_vector);
    RUN_TEST(test_round_trip_pack_and_unpack);
    RUN_TEST(test_flags_bit_layout);
    RUN_TEST(test_corrupted_magic_returns_false);
    RUN_TEST(test_bit_flip_in_payload_fails_crc);
    RUN_TEST(test_out_of_range_temperature_with_valid_crc_returns_false);
    return UNITY_END();
}

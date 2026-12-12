#include <unity.h>

#include <cmath>
#include <initializer_list>

#include "core/SensorManager.h"

namespace {

constexpr SensorConfig kCfg{
    30000,  // floorIntervalMs
    750,    // floorConversionMs
    25,     // floorReadyPollMs
    3,      // floorMaxInvalidStreak
    15000,  // airIntervalMs
    10000,  // pirWarmupMs
    0,      // pirDebounceMs (для базовых тестов фронтов)
};

constexpr SensorConfig kDebouncedCfg{
    30000,
    750,
    25,
    3,
    15000,
    10000,
    60,  // pirDebounceMs
};

class FakeBus : public ISensorBus {
public:
    int floorRequests = 0;
    int readyPolls = 0;
    int airStarts = 0;
    float floorTemp = 27.5f;
    AirReadStatus airStatus = AirReadStatus::Ready;
    float airTemp = 22.0f;
    float airHum = 40.0f;
    bool pir = false;
    bool floorReady = true;

    void requestFloorConversion() override { ++floorRequests; }
    bool isFloorConversionReady() override {
        ++readyPolls;
        return floorReady;
    }
    float readFloorTempC() override { return floorTemp; }
    void startAirRead(uint64_t) override { ++airStarts; }
    AirReadStatus pollAirRead(uint64_t, float& tempC, float& humPct) override {
        if (airStatus == AirReadStatus::Ready) {
            tempC = airTemp;
            humPct = airHum;
        }
        return airStatus;
    }
    bool readPir() override { return pir; }
};

void test_first_update_requests_floor_and_reads_air() {
    FakeBus bus;
    SensorManager sm(bus, 0, kCfg);

    sm.update(0);

    TEST_ASSERT_EQUAL_INT(1, bus.floorRequests);
    TEST_ASSERT_EQUAL_INT(1, bus.airStarts);
    TEST_ASSERT_FALSE(sm.snapshot().floorValid);
    TEST_ASSERT_TRUE(sm.snapshot().airValid);
}

void test_floor_reads_after_conversion_time() {
    FakeBus bus;
    SensorManager sm(bus, 0, kCfg);

    sm.update(0);
    sm.update(749);
    TEST_ASSERT_FALSE(sm.snapshot().floorValid);

    bus.floorTemp = 27.5f;
    sm.update(750);
    TEST_ASSERT_TRUE(sm.snapshot().floorValid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 27.5f, sm.snapshot().floorTempC);
    TEST_ASSERT_EQUAL_UINT64(750ULL, sm.snapshot().floorSampleMs);
    TEST_ASSERT_EQUAL_UINT32(1u, sm.snapshot().floorSampleSeq);
}

void test_poll_intervals() {
    FakeBus bus;
    SensorManager sm(bus, 0, kCfg);

    sm.update(0);
    sm.update(750);
    sm.update(14999);
    TEST_ASSERT_EQUAL_INT(1, bus.airStarts);

    sm.update(15000);
    TEST_ASSERT_EQUAL_INT(2, bus.airStarts);

    sm.update(29999);
    TEST_ASSERT_EQUAL_INT(1, bus.floorRequests);

    sm.update(30000);
    TEST_ASSERT_EQUAL_INT(2, bus.floorRequests);
}

void test_invalid_floor_values_are_rejected() {
    for (float bad : {85.0f, 0.0f, 4.9f, -127.0f, NAN}) {
        FakeBus bus;
        SensorManager sm(bus, 0, kCfg);
        bus.floorTemp = bad;
        sm.update(0);
        sm.update(750);
        TEST_ASSERT_FALSE_MESSAGE(sm.snapshot().floorValid, "invalid floor temp accepted");
    }
}

void test_single_floor_glitch_keeps_valid_until_streak_limit() {
    FakeBus bus;
    SensorManager sm(bus, 0, kCfg);

    bus.floorTemp = 27.0f;
    sm.update(0);
    sm.update(750);
    TEST_ASSERT_TRUE(sm.snapshot().floorValid);
    TEST_ASSERT_EQUAL_UINT32(1u, sm.snapshot().floorSampleSeq);

    // Одиночный сбой: остаёмся валидны, включаем быстрый ретрай 2 с.
    bus.floorTemp = 0.0f;
    sm.update(30000);
    sm.update(30750);
    TEST_ASSERT_TRUE(sm.snapshot().floorValid);
    TEST_ASSERT_EQUAL_UINT32(1u, sm.snapshot().floorErrorCount);

    // Второй подряд сбой через 2 с: всё ещё валидны.
    sm.update(32000);
    sm.update(32750);
    TEST_ASSERT_TRUE(sm.snapshot().floorValid);
    TEST_ASSERT_EQUAL_UINT32(2u, sm.snapshot().floorErrorCount);

    // Третий подряд сбой: теперь помечаем данные невалидными!
    sm.update(34000);
    sm.update(34750);
    TEST_ASSERT_FALSE(sm.snapshot().floorValid);
    TEST_ASSERT_EQUAL_UINT32(3u, sm.snapshot().floorErrorCount);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 27.0f, sm.snapshot().floorTempC);

    // Восстановление на следующем быстром ретрае.
    bus.floorTemp = 26.5f;
    sm.update(36000);
    sm.update(36750);
    TEST_ASSERT_TRUE(sm.snapshot().floorValid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 26.5f, sm.snapshot().floorTempC);
    TEST_ASSERT_EQUAL_UINT32(2u, sm.snapshot().floorSampleSeq);
}

void test_floor_waits_for_conversion_ready_with_throttling() {
    FakeBus bus;
    bus.floorReady = false;
    SensorManager sm(bus, 0, kCfg);

    sm.update(0);
    for (uint64_t t = 750; t < 850; ++t) {
        sm.update(t);
    }
    // 100 мс / 25 мс = ровно 4 опроса (750, 775, 800, 825), а не 100!
    TEST_ASSERT_EQUAL_INT(4, bus.readyPolls);
    TEST_ASSERT_FALSE(sm.snapshot().floorValid);

    bus.floorReady = true;
    bus.floorTemp = 27.2f;
    sm.update(850);
    TEST_ASSERT_TRUE(sm.snapshot().floorValid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 27.2f, sm.snapshot().floorTempC);
}

void test_floor_retries_soon_after_invalid_read() {
    FakeBus bus;
    bus.floorTemp = 85.0f;
    SensorManager sm(bus, 0, kCfg);

    sm.update(0);
    sm.update(850);
    TEST_ASSERT_FALSE(sm.snapshot().floorValid);

    bus.floorTemp = 27.0f;
    sm.update(2000);
    sm.update(2850);
    TEST_ASSERT_TRUE(sm.snapshot().floorValid);
    TEST_ASSERT_EQUAL_INT(2, bus.floorRequests);
}

void test_async_air_pending_then_ready_and_error_counter() {
    FakeBus bus;
    bus.airStatus = AirReadStatus::Pending;
    SensorManager sm(bus, 0, kCfg);

    sm.update(0);
    TEST_ASSERT_FALSE(sm.snapshot().airValid);

    sm.update(2);
    TEST_ASSERT_FALSE(sm.snapshot().airValid);

    bus.airStatus = AirReadStatus::Ready;
    bus.airTemp = 23.4f;
    bus.airHum = 45.6f;
    sm.update(4);
    TEST_ASSERT_TRUE(sm.snapshot().airValid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 23.4f, sm.snapshot().airTempC);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.6f, sm.snapshot().airHumPct);

    bus.airStatus = AirReadStatus::Error;
    sm.update(15000);
    TEST_ASSERT_FALSE(sm.snapshot().airValid);
    TEST_ASSERT_EQUAL_UINT32(1u, sm.snapshot().airErrorCount);

    bus.airStatus = AirReadStatus::Ready;
    sm.update(30000);
    TEST_ASSERT_TRUE(sm.snapshot().airValid);
}

void test_pir_warmup_and_edge_latching() {
    FakeBus bus;
    SensorManager sm(bus, 0, kCfg);

    sm.update(0);

    bus.pir = true;
    sm.update(5000);
    TEST_ASSERT_FALSE(sm.takeMotionStarted());
    TEST_ASSERT_TRUE(sm.snapshot().pirRaw);

    sm.update(10000);
    TEST_ASSERT_FALSE(sm.takeMotionStarted());

    bus.pir = false;
    sm.update(10001);
    TEST_ASSERT_TRUE(sm.takeMotionStopped());

    bus.pir = true;
    sm.update(10002);
    TEST_ASSERT_TRUE(sm.takeMotionStarted());
    TEST_ASSERT_FALSE(sm.takeMotionStarted());
    TEST_ASSERT_EQUAL_UINT64(10002ULL, sm.snapshot().lastMotionMs);

    bus.pir = false;
    sm.update(10003);
    TEST_ASSERT_TRUE(sm.takeMotionStopped());
    TEST_ASSERT_FALSE(sm.takeMotionStopped());
}

void test_pir_debounce_filters_short_glitches() {
    FakeBus bus;
    SensorManager sm(bus, 0, kDebouncedCfg);

    sm.update(0);
    sm.update(10000);

    // Короткая помеха 30 мс (< 60 мс) игнорируется.
    bus.pir = true;
    sm.update(11000);
    sm.update(11030);
    bus.pir = false;
    sm.update(11031);
    TEST_ASSERT_FALSE(sm.takeMotionStarted());

    // Устойчивый сигнал >= 60 мс порождает ровно один фронт.
    bus.pir = true;
    sm.update(12000);
    sm.update(12059);
    TEST_ASSERT_FALSE(sm.takeMotionStarted());
    sm.update(12060);
    TEST_ASSERT_TRUE(sm.takeMotionStarted());
    TEST_ASSERT_FALSE(sm.takeMotionStarted());
}

void test_pir_high_at_boot_does_not_trigger_after_warmup() {
    FakeBus bus;
    bus.pir = true;
    SensorManager sm(bus, 0, kCfg);

    sm.update(0);
    sm.update(10000);
    TEST_ASSERT_FALSE(sm.takeMotionStarted());
}

void test_pir_warmup_stays_latched_after_50_days() {
    FakeBus bus;
    SensorManager sm(bus, 0, kCfg);

    sm.update(0);
    sm.update(10000);

    constexpr uint64_t kAfter50Days = (1ULL << 32) + 500ULL;
    bus.pir = true;
    sm.update(kAfter50Days);
    TEST_ASSERT_TRUE(sm.takeMotionStarted());
}

}  // namespace

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_first_update_requests_floor_and_reads_air);
    RUN_TEST(test_floor_reads_after_conversion_time);
    RUN_TEST(test_poll_intervals);
    RUN_TEST(test_invalid_floor_values_are_rejected);
    RUN_TEST(test_single_floor_glitch_keeps_valid_until_streak_limit);
    RUN_TEST(test_floor_waits_for_conversion_ready_with_throttling);
    RUN_TEST(test_floor_retries_soon_after_invalid_read);
    RUN_TEST(test_async_air_pending_then_ready_and_error_counter);
    RUN_TEST(test_pir_warmup_and_edge_latching);
    RUN_TEST(test_pir_debounce_filters_short_glitches);
    RUN_TEST(test_pir_high_at_boot_does_not_trigger_after_warmup);
    RUN_TEST(test_pir_warmup_stays_latched_after_50_days);
    return UNITY_END();
}

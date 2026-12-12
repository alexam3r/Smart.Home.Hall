#include <unity.h>

#include <cstring>
#include <vector>

#include "MqttTopics.h"
#include "core/MqttRouter.h"
#include "core/StatePublisher.h"

namespace {

class FakeCommandSink : public IMqttCommandSink {
public:
    int lightPowerCalls = 0;
    bool lightPowerValue = false;

    int lightBrightnessCalls = 0;
    uint8_t lightBrightnessValue = 0;

    int lightMotionCalls = 0;
    bool lightMotionValue = false;

    int floorPowerCalls = 0;
    bool floorPowerValue = false;

    int floorMotionCalls = 0;
    bool floorMotionValue = false;

    int floorTargetCalls = 0;
    float floorTargetValue = 0.0f;

    int totalCalls() const {
        return lightPowerCalls + lightBrightnessCalls + lightMotionCalls +
               floorPowerCalls + floorMotionCalls + floorTargetCalls;
    }

    void onLightPower(bool on) override {
        ++lightPowerCalls;
        lightPowerValue = on;
    }
    void onLightBrightness(uint8_t percent) override {
        ++lightBrightnessCalls;
        lightBrightnessValue = percent;
    }
    void onLightMotionMode(bool on) override {
        ++lightMotionCalls;
        lightMotionValue = on;
    }
    void onFloorPower(bool on) override {
        ++floorPowerCalls;
        floorPowerValue = on;
    }
    void onFloorMotionMode(bool on) override {
        ++floorMotionCalls;
        floorMotionValue = on;
    }
    void onFloorTargetTemp(float targetC) override {
        ++floorTargetCalls;
        floorTargetValue = targetC;
    }
};

struct PublishedMsg {
    char topic[64];
    char payload[32];
    bool retained;
};

class FakeMqttPublisher : public IMqttPublisher {
public:
    bool nextResult = true;
    int failAfter = -1;
    std::vector<PublishedMsg> messages;

    bool publish(const char* topic, const char* payload, bool retained) override {
        if (failAfter == 0) {
            return false;
        }
        if (failAfter > 0) {
            --failAfter;
        }
        if (!nextResult) {
            return false;
        }
        PublishedMsg msg{};
        std::strncpy(msg.topic, topic, sizeof(msg.topic) - 1);
        std::strncpy(msg.payload, payload, sizeof(msg.payload) - 1);
        msg.retained = retained;
        messages.push_back(msg);
        return true;
    }
};

bool dispatchStr(MqttRouter& router, const char* topic, const char* payload) {
    return router.dispatch(topic, reinterpret_cast<const uint8_t*>(payload), std::strlen(payload));
}

void test_router_valid_on_off_commands() {
    FakeCommandSink sink;
    MqttRouter router(sink);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::LIGHT_CMD, "ON"));
    TEST_ASSERT_EQUAL_INT(1, sink.lightPowerCalls);
    TEST_ASSERT_TRUE(sink.lightPowerValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::LIGHT_CMD, "OFF"));
    TEST_ASSERT_EQUAL_INT(2, sink.lightPowerCalls);
    TEST_ASSERT_FALSE(sink.lightPowerValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::LIGHT_MOTION_CMD, "ON"));
    TEST_ASSERT_EQUAL_INT(1, sink.lightMotionCalls);
    TEST_ASSERT_TRUE(sink.lightMotionValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::LIGHT_MOTION_CMD, "OFF"));
    TEST_ASSERT_EQUAL_INT(2, sink.lightMotionCalls);
    TEST_ASSERT_FALSE(sink.lightMotionValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::FLOOR_CMD, "ON"));
    TEST_ASSERT_EQUAL_INT(1, sink.floorPowerCalls);
    TEST_ASSERT_TRUE(sink.floorPowerValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::FLOOR_CMD, "OFF"));
    TEST_ASSERT_EQUAL_INT(2, sink.floorPowerCalls);
    TEST_ASSERT_FALSE(sink.floorPowerValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::FLOOR_MOTION_CMD, "ON"));
    TEST_ASSERT_EQUAL_INT(1, sink.floorMotionCalls);
    TEST_ASSERT_TRUE(sink.floorMotionValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::FLOOR_MOTION_CMD, "OFF"));
    TEST_ASSERT_EQUAL_INT(2, sink.floorMotionCalls);
    TEST_ASSERT_FALSE(sink.floorMotionValue);
}

void test_router_brightness_valid_and_clamp() {
    FakeCommandSink sink;
    MqttRouter router(sink);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::LIGHT_BRIGHTNESS_CMD, "0"));
    TEST_ASSERT_EQUAL_UINT8(1, sink.lightBrightnessValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::LIGHT_BRIGHTNESS_CMD, "150"));
    TEST_ASSERT_EQUAL_UINT8(100, sink.lightBrightnessValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::LIGHT_BRIGHTNESS_CMD, "42"));
    TEST_ASSERT_EQUAL_UINT8(42, sink.lightBrightnessValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::LIGHT_BRIGHTNESS_CMD, "75 \r\n"));
    TEST_ASSERT_EQUAL_UINT8(75, sink.lightBrightnessValue);

    TEST_ASSERT_EQUAL_INT(4, sink.lightBrightnessCalls);
}

void test_router_floor_target_valid() {
    FakeCommandSink sink;
    MqttRouter router(sink);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::FLOOR_TARGET_CMD, "25.0"));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 25.0f, sink.floorTargetValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::FLOOR_TARGET_CMD, "30.5"));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.5f, sink.floorTargetValue);

    TEST_ASSERT_TRUE(dispatchStr(router, mqtt::FLOOR_TARGET_CMD, "35.0\n"));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 35.0f, sink.floorTargetValue);

    TEST_ASSERT_EQUAL_INT(3, sink.floorTargetCalls);
}

void test_router_rejects_garbage_and_invalid_inputs() {
    FakeCommandSink sink;
    MqttRouter router(sink);

    const char* badOnOff[] = {"", "on", "1", "true", "OFF "};
    const char* onOffTopics[] = {
        mqtt::LIGHT_CMD, mqtt::LIGHT_MOTION_CMD, mqtt::FLOOR_CMD, mqtt::FLOOR_MOTION_CMD
    };
    for (const char* topic : onOffTopics) {
        for (const char* payload : badOnOff) {
            TEST_ASSERT_FALSE(dispatchStr(router, topic, payload));
        }
    }

    const char* badBrightness[] = {"", "abc", "50x", "  "};
    for (const char* payload : badBrightness) {
        TEST_ASSERT_FALSE(dispatchStr(router, mqtt::LIGHT_BRIGHTNESS_CMD, payload));
    }

    const char* badTargets[] = {
        "", "abc", "nan", "inf", "-inf", "24.9", "35.1", "300", "28.5abc"
    };
    for (const char* payload : badTargets) {
        TEST_ASSERT_FALSE(dispatchStr(router, mqtt::FLOOR_TARGET_CMD, payload));
    }

    TEST_ASSERT_FALSE(dispatchStr(router, "home/hall/unknown", "ON"));

    const char oversized[33] = "12345678901234567890123456789012";
    TEST_ASSERT_FALSE(router.dispatch(mqtt::LIGHT_CMD,
                                      reinterpret_cast<const uint8_t*>(oversized), 32));
    TEST_ASSERT_FALSE(router.dispatch(nullptr, reinterpret_cast<const uint8_t*>("ON"), 2));
    TEST_ASSERT_FALSE(router.dispatch(mqtt::LIGHT_CMD, nullptr, 2));

    TEST_ASSERT_EQUAL_INT(0, sink.totalCalls());
}

void test_state_publisher_only_dirty_topics_flushed() {
    StatePublisher sp;
    FakeMqttPublisher pub;

    TEST_ASSERT_FALSE(sp.hasPending());
    TEST_ASSERT_TRUE(sp.flush(pub));
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(pub.messages.size()));

    sp.setLightState(true);
    sp.setBrightness(64);
    TEST_ASSERT_TRUE(sp.hasPending());
    TEST_ASSERT_TRUE(sp.flush(pub));
    TEST_ASSERT_FALSE(sp.hasPending());

    TEST_ASSERT_EQUAL_INT(2, static_cast<int>(pub.messages.size()));
    TEST_ASSERT_EQUAL_STRING(mqtt::LIGHT_STATE, pub.messages[0].topic);
    TEST_ASSERT_EQUAL_STRING("ON", pub.messages[0].payload);
    TEST_ASSERT_TRUE(pub.messages[0].retained);

    TEST_ASSERT_EQUAL_STRING(mqtt::LIGHT_BRIGHTNESS_STATE, pub.messages[1].topic);
    TEST_ASSERT_EQUAL_STRING("64", pub.messages[1].payload);
    TEST_ASSERT_TRUE(pub.messages[1].retained);
}

void test_state_publisher_target_uses_state_topic_with_retain() {
    StatePublisher sp;
    FakeMqttPublisher pub;

    sp.setFloorTarget(28.5f);
    TEST_ASSERT_TRUE(sp.flush(pub));
    TEST_ASSERT_EQUAL_INT(1, static_cast<int>(pub.messages.size()));
    TEST_ASSERT_EQUAL_STRING(mqtt::FLOOR_TARGET_STATE, pub.messages[0].topic);
    TEST_ASSERT_TRUE(std::strcmp(pub.messages[0].topic, mqtt::FLOOR_TARGET_CMD) != 0);
    TEST_ASSERT_EQUAL_STRING("28.5", pub.messages[0].payload);
    TEST_ASSERT_TRUE(pub.messages[0].retained);
}

void test_state_publisher_mark_all_dirty_and_retained_flags() {
    StatePublisher sp;
    FakeMqttPublisher pub;

    sp.markAllDirty(true);
    TEST_ASSERT_TRUE(sp.hasPending());
    TEST_ASSERT_TRUE(sp.flush(pub));
    TEST_ASSERT_FALSE(sp.hasPending());
    TEST_ASSERT_EQUAL_INT(8, static_cast<int>(pub.messages.size()));

    bool sawLightMove = false;
    int retainedCount = 0;
    for (const PublishedMsg& msg : pub.messages) {
        if (std::strcmp(msg.topic, mqtt::LIGHT_MOVE) == 0) {
            sawLightMove = true;
            TEST_ASSERT_FALSE(msg.retained);
        } else {
            TEST_ASSERT_TRUE(msg.retained);
            ++retainedCount;
        }
    }
    TEST_ASSERT_TRUE(sawLightMove);
    TEST_ASSERT_EQUAL_INT(7, retainedCount);

    pub.messages.clear();
    sp.markAllDirty(false);
    TEST_ASSERT_TRUE(sp.flush(pub));
    TEST_ASSERT_EQUAL_INT(7, static_cast<int>(pub.messages.size()));
    for (const PublishedMsg& msg : pub.messages) {
        TEST_ASSERT_TRUE(std::strcmp(msg.topic, mqtt::LIGHT_MOVE) != 0);
        TEST_ASSERT_TRUE(msg.retained);
    }
}

void test_state_publisher_keeps_dirty_bit_on_publish_failure() {
    StatePublisher sp;
    FakeMqttPublisher pub;
    pub.failAfter = 1;

    sp.setLightState(true);
    sp.setFloorMaster(true);

    TEST_ASSERT_FALSE(sp.flush(pub));
    TEST_ASSERT_TRUE(sp.hasPending());
    TEST_ASSERT_EQUAL_INT(1, static_cast<int>(pub.messages.size()));
    TEST_ASSERT_EQUAL_STRING(mqtt::LIGHT_STATE, pub.messages[0].topic);

    pub.failAfter = -1;
    TEST_ASSERT_TRUE(sp.flush(pub));
    TEST_ASSERT_FALSE(sp.hasPending());
    TEST_ASSERT_EQUAL_INT(2, static_cast<int>(pub.messages.size()));
    TEST_ASSERT_EQUAL_STRING(mqtt::FLOOR_STATE, pub.messages[1].topic);
    TEST_ASSERT_EQUAL_STRING("ON", pub.messages[1].payload);
}

}  // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_router_valid_on_off_commands);
    RUN_TEST(test_router_brightness_valid_and_clamp);
    RUN_TEST(test_router_floor_target_valid);
    RUN_TEST(test_router_rejects_garbage_and_invalid_inputs);
    RUN_TEST(test_state_publisher_only_dirty_topics_flushed);
    RUN_TEST(test_state_publisher_target_uses_state_topic_with_retain);
    RUN_TEST(test_state_publisher_mark_all_dirty_and_retained_flags);
    RUN_TEST(test_state_publisher_keeps_dirty_bit_on_publish_failure);
    return UNITY_END();
}

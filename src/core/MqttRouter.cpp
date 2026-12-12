#include "core/MqttRouter.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "Config.h"
#include "MqttTopics.h"

namespace {

bool parseOnOff(const char* message, bool& outOn) {
    if (std::strcmp(message, "ON") == 0) {
        outOn = true;
        return true;
    }
    if (std::strcmp(message, "OFF") == 0) {
        outOn = false;
        return true;
    }
    return false;
}

bool isTrailingWhitespaceOnly(const char* ptr) {
    while (*ptr != '\0') {
        if (*ptr != ' ' && *ptr != '\t' && *ptr != '\r' && *ptr != '\n') {
            return false;
        }
        ++ptr;
    }
    return true;
}

}  // namespace

MqttRouter::MqttRouter(IMqttCommandSink& sink) : sink_(sink) {}

bool MqttRouter::dispatch(const char* topic, const uint8_t* payload, size_t length) {
    char message[32];
    if (topic == nullptr || payload == nullptr || length == 0 || length >= sizeof(message)) {
        return false;
    }
    if (std::memchr(payload, '\0', length) != nullptr) {
        return false;
    }

    std::memcpy(message, payload, length);
    message[length] = '\0';

    if (std::strcmp(topic, mqtt::LIGHT_CMD) == 0) {
        bool on = false;
        if (!parseOnOff(message, on)) {
            return false;
        }
        sink_.onLightPower(on);
        return true;
    }

    if (std::strcmp(topic, mqtt::LIGHT_MOTION_CMD) == 0) {
        bool on = false;
        if (!parseOnOff(message, on)) {
            return false;
        }
        sink_.onLightMotionMode(on);
        return true;
    }

    if (std::strcmp(topic, mqtt::FLOOR_CMD) == 0) {
        bool on = false;
        if (!parseOnOff(message, on)) {
            return false;
        }
        sink_.onFloorPower(on);
        return true;
    }

    if (std::strcmp(topic, mqtt::FLOOR_MOTION_CMD) == 0) {
        bool on = false;
        if (!parseOnOff(message, on)) {
            return false;
        }
        sink_.onFloorMotionMode(on);
        return true;
    }

    if (std::strcmp(topic, mqtt::LIGHT_BRIGHTNESS_CMD) == 0) {
        char* endPtr = nullptr;
        long value = std::strtol(message, &endPtr, 10);
        if (endPtr == message || !isTrailingWhitespaceOnly(endPtr)) {
            return false;
        }
        if (value < 1L) {
            value = 1L;
        } else if (value > 100L) {
            value = 100L;
        }
        sink_.onLightBrightness(static_cast<uint8_t>(value));
        return true;
    }

    if (std::strcmp(topic, mqtt::FLOOR_TARGET_CMD) == 0) {
        char* endPtr = nullptr;
        const float targetC = std::strtof(message, &endPtr);
        if (endPtr == message || !isTrailingWhitespaceOnly(endPtr) ||
            !std::isfinite(targetC) ||
            targetC < cfg::FLOOR_MIN_TARGET_C || targetC > cfg::FLOOR_MAX_TARGET_C) {
            return false;
        }
        sink_.onFloorTargetTemp(targetC);
        return true;
    }

    return false;
}

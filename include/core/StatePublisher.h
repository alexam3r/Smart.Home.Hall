#pragma once

#include <cstdint>

#include "Config.h"

// Транспорт публикации MQTT-сообщений (абстракция над PubSubClient).
class IMqttPublisher {
public:
    virtual ~IMqttPublisher() = default;
    virtual bool publish(const char* topic, const char* payload, bool retained) = 0;
};

// Теневой кеш состояний и отложенная публикация грязных топиков из loop().
class StatePublisher {
public:
    void setLightState(bool on);
    void setBrightness(uint8_t percent);
    void setLightMotion(bool on);
    void setFloorMaster(bool on);
    void setFloorHeat(bool on);
    void setFloorMotion(bool on);
    void setFloorTarget(float targetC);
    void setPirMove(bool active);

    // Помечает все состояния к повторной публикации (например, при реконнекте).
    void markAllDirty(bool includePirMove = true);

    bool hasPending() const;

    // Публикует все помеченные топики; снимает флаг только при успешной отправке.
    bool flush(IMqttPublisher& pub);

private:
    enum DirtyBit : uint16_t {
        BIT_LIGHT_STATE = 1u << 0,
        BIT_LIGHT_BRIGHTNESS_STATE = 1u << 1,
        BIT_LIGHT_MOTION_STATE = 1u << 2,
        BIT_FLOOR_STATE = 1u << 3,
        BIT_FLOOR_HEAT_STATE = 1u << 4,
        BIT_FLOOR_MOTION_STATE = 1u << 5,
        BIT_FLOOR_TARGET_STATE = 1u << 6,
        BIT_LIGHT_MOVE = 1u << 7,
    };

    static constexpr uint16_t ALL_RETAINED_MASK =
        BIT_LIGHT_STATE |
        BIT_LIGHT_BRIGHTNESS_STATE |
        BIT_LIGHT_MOTION_STATE |
        BIT_FLOOR_STATE |
        BIT_FLOOR_HEAT_STATE |
        BIT_FLOOR_MOTION_STATE |
        BIT_FLOOR_TARGET_STATE;

    void publishIfDirty(IMqttPublisher& pub, uint16_t bit, const char* topic,
                        const char* payload, bool retained);

    bool lightOn_ = false;
    uint8_t brightness_ = cfg::LIGHT_DEFAULT_BRIGHTNESS;
    bool lightMotion_ = false;
    bool floorMaster_ = false;
    bool floorHeat_ = false;
    bool floorMotion_ = false;
    float floorTargetC_ = cfg::FLOOR_DEFAULT_TARGET_C;
    bool pirMove_ = false;
    uint16_t dirtyMask_ = 0;
};

#include "core/StatePublisher.h"

#include <cstdio>

#include "MqttTopics.h"

namespace {

const char* onOffPayload(bool on) {
    return on ? "ON" : "OFF";
}

}  // namespace

void StatePublisher::setLightState(bool on) {
    lightOn_ = on;
    dirtyMask_ |= BIT_LIGHT_STATE;
}

void StatePublisher::setBrightness(uint8_t percent) {
    brightness_ = percent;
    dirtyMask_ |= BIT_LIGHT_BRIGHTNESS_STATE;
}

void StatePublisher::setLightMotion(bool on) {
    lightMotion_ = on;
    dirtyMask_ |= BIT_LIGHT_MOTION_STATE;
}

void StatePublisher::setFloorMaster(bool on) {
    floorMaster_ = on;
    dirtyMask_ |= BIT_FLOOR_STATE;
}

void StatePublisher::setFloorHeat(bool on) {
    floorHeat_ = on;
    dirtyMask_ |= BIT_FLOOR_HEAT_STATE;
}

void StatePublisher::setFloorMotion(bool on) {
    floorMotion_ = on;
    dirtyMask_ |= BIT_FLOOR_MOTION_STATE;
}

void StatePublisher::setFloorTarget(float targetC) {
    floorTargetC_ = targetC;
    dirtyMask_ |= BIT_FLOOR_TARGET_STATE;
}

void StatePublisher::setPirMove(bool active) {
    pirMove_ = active;
    dirtyMask_ |= BIT_LIGHT_MOVE;
}

void StatePublisher::markAllDirty(bool includePirMove) {
    dirtyMask_ |= ALL_RETAINED_MASK;
    if (includePirMove) {
        dirtyMask_ |= BIT_LIGHT_MOVE;
    }
}

bool StatePublisher::hasPending() const {
    return dirtyMask_ != 0;
}

void StatePublisher::publishIfDirty(IMqttPublisher& pub, uint16_t bit, const char* topic,
                                    const char* payload, bool retained) {
    if ((dirtyMask_ & bit) == 0) {
        return;
    }
    if (pub.publish(topic, payload, retained)) {
        dirtyMask_ &= static_cast<uint16_t>(~bit);
    }
}

bool StatePublisher::flush(IMqttPublisher& pub) {
    publishIfDirty(pub, BIT_LIGHT_STATE, mqtt::LIGHT_STATE, onOffPayload(lightOn_), true);

    if ((dirtyMask_ & BIT_LIGHT_BRIGHTNESS_STATE) != 0) {
        char buf[8];
        std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(brightness_));
        publishIfDirty(pub, BIT_LIGHT_BRIGHTNESS_STATE, mqtt::LIGHT_BRIGHTNESS_STATE, buf, true);
    }

    publishIfDirty(pub, BIT_LIGHT_MOTION_STATE, mqtt::LIGHT_MOTION_STATE,
                   onOffPayload(lightMotion_), true);
    publishIfDirty(pub, BIT_FLOOR_STATE, mqtt::FLOOR_STATE, onOffPayload(floorMaster_), true);
    publishIfDirty(pub, BIT_FLOOR_HEAT_STATE, mqtt::FLOOR_HEAT_STATE,
                   onOffPayload(floorHeat_), true);
    publishIfDirty(pub, BIT_FLOOR_MOTION_STATE, mqtt::FLOOR_MOTION_STATE,
                   onOffPayload(floorMotion_), true);

    if ((dirtyMask_ & BIT_FLOOR_TARGET_STATE) != 0) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%.1f", static_cast<double>(floorTargetC_));
        publishIfDirty(pub, BIT_FLOOR_TARGET_STATE, mqtt::FLOOR_TARGET_STATE, buf, true);
    }

    publishIfDirty(pub, BIT_LIGHT_MOVE, mqtt::LIGHT_MOVE, onOffPayload(pirMove_), false);

    return dirtyMask_ == 0;
}

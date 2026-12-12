#pragma once

#include <cstdint>

class IRelayOutput {
public:
    virtual ~IRelayOutput() = default;
    virtual void writeRelay(bool on) = 0;
};

class IFloorObserver {
public:
    virtual ~IFloorObserver() = default;
    virtual void onMasterChanged(bool on) = 0;
    virtual void onHeatChanged(bool on) = 0;
    virtual void onMotionModeChanged(bool on) = 0;
    virtual void onTargetChanged(float targetC) = 0;
};

struct FloorConfig {
    float hysteresisC;
    uint32_t motionTimeoutMs;
    uint32_t safetyTimeoutMs;
    uint32_t staleTimeoutMs;
    float defaultTargetC;
    float minTargetC;
    float maxTargetC;
    float hardMaxTempC;
};

class FloorThermostat {
public:
    FloorThermostat(IRelayOutput& relay, IFloorObserver& observer, FloorConfig config, uint64_t now);

    void setMaster(bool on, uint64_t now);
    void setMotionMode(bool on, uint64_t now);
    bool setTarget(float targetC, uint64_t now);
    void onMotion(uint64_t now);
    void onSample(float floorTempC, uint64_t now);
    void onSensorInvalid(uint64_t now);
    void update(uint64_t now);

    bool master() const { return master_; }
    bool heat() const { return heat_; }
    bool motionMode() const { return motionMode_; }
    float target() const { return target_; }

private:
    void recomputeHeat(uint64_t now);
    uint32_t windowTimeoutMs() const;

    IRelayOutput& relay_;
    IFloorObserver& observer_;
    FloorConfig config_;

    bool master_ = false;
    bool motionMode_ = false;
    bool heat_ = false;
    float target_;

    bool hasSample_ = false;
    float floorTempC_ = 0.0f;
    uint64_t lastValidSampleMs_ = 0;
    uint64_t lastActivityMs_ = 0;
};

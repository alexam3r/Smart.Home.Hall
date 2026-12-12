#pragma once

#include <cstdint>

enum class AirReadStatus : uint8_t {
    Pending = 0,
    Ready = 1,
    Error = 2,
};

// Абстракция над датчиками: позволяет тестировать автомат на хосте.
class ISensorBus {
public:
    virtual ~ISensorBus() = default;

    // Запускает преобразование DS18B20 и сразу возвращает управление.
    virtual void requestFloorConversion() = 0;
    // Готово ли преобразование DS18B20 (для асинхронного ожидания).
    virtual bool isFloorConversionReady() = 0;
    // Читает результат последнего преобразования (может вернуть 85/0/-127).
    virtual float readFloorTempC() = 0;

    // Неблокирующий цикл чтения AM2320.
    virtual void startAirRead(uint64_t now) = 0;
    virtual AirReadStatus pollAirRead(uint64_t now, float& tempC, float& humPct) = 0;

    virtual bool readPir() = 0;
};

struct SensorConfig {
    uint32_t floorIntervalMs;
    uint32_t floorConversionMs;
    uint32_t floorReadyPollMs;
    uint8_t floorMaxInvalidStreak;
    uint32_t airIntervalMs;
    uint32_t pirWarmupMs;
    uint32_t pirDebounceMs;
};

struct SensorSnapshot {
    bool floorValid = false;
    float floorTempC = 0.0f;
    float floorLastReadC = 0.0f;
    uint64_t floorSampleMs = 0;
    uint32_t floorSampleSeq = 0;
    uint32_t floorErrorCount = 0;

    bool airValid = false;
    float airTempC = 0.0f;
    float airHumPct = 0.0f;
    uint32_t airErrorCount = 0;

    bool pirRaw = false;
    uint64_t lastMotionMs = 0;
};

class SensorManager {
public:
    SensorManager(ISensorBus& bus, uint64_t bootMs, SensorConfig config);

    void update(uint64_t now);
    const SensorSnapshot& snapshot() const { return snapshot_; }

    // Фронты PIR забираются один раз.
    bool takeMotionStarted();
    bool takeMotionStopped();

private:
    enum class FloorState : uint8_t { Idle, Waiting };
    enum class AirState : uint8_t { Idle, Reading };

    ISensorBus& bus_;
    SensorConfig config_;
    uint64_t bootMs_;

    SensorSnapshot snapshot_{};

    FloorState floorState_ = FloorState::Idle;
    bool floorRequested_ = false;
    bool floorRetry_ = false;
    bool readyPolled_ = false;
    uint8_t floorInvalidStreak_ = 0;
    uint64_t lastFloorRequestMs_ = 0;
    uint64_t lastReadyPollMs_ = 0;

    AirState airState_ = AirState::Idle;
    bool airInitialized_ = false;
    uint64_t lastAirMs_ = 0;

    bool pirInitialized_ = false;
    bool pirWarmedUp_ = false;
    bool stablePir_ = false;
    bool candidatePir_ = false;
    uint64_t pirChangedAtMs_ = 0;
    bool motionStarted_ = false;
    bool motionStopped_ = false;
};

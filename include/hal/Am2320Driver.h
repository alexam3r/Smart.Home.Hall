#pragma once

#include <cstdint>

enum class Am2320Status : uint8_t {
    Idle,
    Pending,
    Ready,
    Error
};

// Неблокирующий I2C-драйвер датчика AM2320 (конечный автомат без delay()).
class Am2320Driver {
public:
    // Запускает цикл чтения: отправляет импульс пробуждения спящего датчика.
    void start(uint64_t now);

    // Продвигает конечный автомат и при завершении заполняет tempC и humPct.
    Am2320Status poll(uint64_t now, float& tempC, float& humPct);

private:
    enum class State : uint8_t {
        Idle,
        Waking,
        WaitingData
    };

    State state_ = State::Idle;
    uint64_t stepAtMs_ = 0;
};

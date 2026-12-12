#pragma once

#include <cstddef>
#include <cstdint>

// Получатель валидных MQTT-команд от контроллеров зон.
class IMqttCommandSink {
public:
    virtual ~IMqttCommandSink() = default;
    virtual void onLightPower(bool on) = 0;
    virtual void onLightBrightness(uint8_t percent) = 0;
    virtual void onLightMotionMode(bool on) = 0;
    virtual void onFloorPower(bool on) = 0;
    virtual void onFloorMotionMode(bool on) = 0;
    virtual void onFloorTargetTemp(float targetC) = 0;
};

// Разбирает и валидирует входящие MQTT-команды без динамической памяти.
class MqttRouter {
public:
    explicit MqttRouter(IMqttCommandSink& sink);

    // Возвращает true, если топик и payload распознаны, валидны и переданы в sink.
    bool dispatch(const char* topic, const uint8_t* payload, size_t length);

private:
    IMqttCommandSink& sink_;
};

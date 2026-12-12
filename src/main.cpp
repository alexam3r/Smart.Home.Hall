#include <Arduino.h>

#include "Config.h"
#include "MqttTopics.h"
#include "NetworkManager.h"
#if __has_include("Secrets.h")
#include "Secrets.h"
#else
#warning "include/Secrets.h not found - using placeholders from Secrets.h.example"
#include "Secrets.h.example"
#endif
#include "core/FloorThermostat.h"
#include "core/LightController.h"
#include "core/StatePublisher.h"
#include "core/TelemetryFormatter.h"
#include "core/TimeUtils.h"
#include "hal/ArduinoPwm.h"
#include "hal/ArduinoRelay.h"
#include "hal/ArduinoSensors.h"

namespace {

inline uint64_t nowMs() {
    return micros64() / 1000ULL;
}

constexpr SensorConfig kSensorConfig{
    cfg::FLOOR_INTERVAL_MS,
    cfg::FLOOR_CONVERSION_MS,
    cfg::FLOOR_READY_POLL_MS,
    cfg::FLOOR_MAX_INVALID_STREAK,
    cfg::AIR_INTERVAL_MS,
    cfg::PIR_WARMUP_MS,
    cfg::PIR_DEBOUNCE_MS,
};

constexpr LightConfig kLightConfig{
    cfg::LIGHT_FADE_MS,
    cfg::LIGHT_MIN_FADE_MS,
    cfg::LIGHT_STEP_MS,
    cfg::LIGHT_PIR_TIMEOUT_MS,
    cfg::LIGHT_SAFETY_TIMEOUT_MS,
    cfg::LIGHT_DEFAULT_BRIGHTNESS,
    cfg::PWM_RANGE,
};

constexpr FloorConfig kFloorConfig{
    cfg::FLOOR_HYSTERESIS_C,
    cfg::FLOOR_MOTION_TIMEOUT_MS,
    cfg::FLOOR_SAFETY_TIMEOUT_MS,
    cfg::FLOOR_STALE_TIMEOUT_MS,
    cfg::FLOOR_DEFAULT_TARGET_C,
    cfg::FLOOR_MIN_TARGET_C,
    cfg::FLOOR_MAX_TARGET_C,
    cfg::FLOOR_HARD_MAX_TEMP_C,
};

StatePublisher statePublisher;

class SerialLightObserver : public ILightObserver {
public:
    void onLightStateChanged(bool on) override {
        Serial.printf_P(PSTR("[LIGHT] state -> %s\n"), on ? "ON" : "OFF");
        statePublisher.setLightState(on);
    }

    void onBrightnessSettled(uint8_t percent) override {
        Serial.printf_P(PSTR("[LIGHT] brightness settled -> %u%%\n"), percent);
        statePublisher.setBrightness(percent);
    }

    void onMotionModeChanged(bool on) override {
        Serial.printf_P(PSTR("[LIGHT] motion mode -> %s\n"), on ? "ON" : "OFF");
        statePublisher.setLightMotion(on);
    }
};

class SerialFloorObserver : public IFloorObserver {
public:
    void onMasterChanged(bool on) override {
        Serial.printf_P(PSTR("[FLOOR] master -> %s\n"), on ? "ON" : "OFF");
        statePublisher.setFloorMaster(on);
    }

    void onHeatChanged(bool on) override {
        Serial.printf_P(PSTR("[FLOOR] relay -> %s\n"), on ? "ON" : "OFF");
        statePublisher.setFloorHeat(on);
    }

    void onMotionModeChanged(bool on) override {
        Serial.printf_P(PSTR("[FLOOR] motion mode -> %s\n"), on ? "ON" : "OFF");
        statePublisher.setFloorMotion(on);
    }

    void onTargetChanged(float targetC) override {
        Serial.printf_P(PSTR("[FLOOR] target -> %.1fC\n"), static_cast<double>(targetC));
        statePublisher.setFloorTarget(targetC);
    }
};

class CommandSink : public IMqttCommandSink {
public:
    void attach(LightController* light, FloorThermostat* floor) {
        light_ = light;
        floor_ = floor;
    }

    void onLightPower(bool on) override {
        if (light_ != nullptr) light_->setPower(on, nowMs());
    }
    void onLightBrightness(uint8_t percent) override {
        if (light_ != nullptr) light_->setBrightness(percent, nowMs());
    }
    void onLightMotionMode(bool on) override {
        if (light_ != nullptr) light_->setMotionMode(on, nowMs());
    }
    void onFloorPower(bool on) override {
        if (floor_ != nullptr) floor_->setMaster(on, nowMs());
    }
    void onFloorMotionMode(bool on) override {
        if (floor_ != nullptr) floor_->setMotionMode(on, nowMs());
    }
    void onFloorTargetTemp(float targetC) override {
        if (floor_ != nullptr) floor_->setTarget(targetC, nowMs());
    }

private:
    LightController* light_ = nullptr;
    FloorThermostat* floor_ = nullptr;
};

ArduinoPwm pwm;
ArduinoRelay relay;
ArduinoSensors sensorBus;

SerialLightObserver lightObserver;
SerialFloorObserver floorObserver;

LightController light(pwm, lightObserver, kLightConfig, 0);
FloorThermostat floorThermostat(relay, floorObserver, kFloorConfig, 0);

class NetworkEvents : public INetworkEvents {
public:
    void attach(NetworkManager* network) { network_ = network; }

    void onMqttConnected(bool firstConnect) override {
        // Ресинхронизация всех актуальных состояний при старте и каждом реконнекте.
        statePublisher.markAllDirty(firstConnect);
        if (network_ != nullptr) {
            statePublisher.flush(*network_);
        }
    }

    void onWatchdogReboot() override {
        // Безопасное отключение нагрузок перед программной перезагрузкой.
        relay.writeRelay(false);
        pwm.writeDuty(0);
    }

private:
    NetworkManager* network_ = nullptr;
};

CommandSink commandSink;
NetworkEvents networkEvents;
NetworkManager network(commandSink, networkEvents, WIFI_SSID, WIFI_PASS, MQTT_USER, MQTT_PASS,
                       cfg::MQTT_CLIENT_ID);

SensorManager sensors(sensorBus, 0, kSensorConfig);

uint64_t lastSensorLogMs = 0;
uint32_t lastFloorSampleSeq = 0;
bool lastFloorValid = false;
uint64_t lastTelemetryMs = 0;

void publishTelemetry(uint64_t now, const SensorSnapshot& snapshot) {
    TelemetryData data{};
    data.lightOn = light.isOn();
    data.lightMotionMode = light.motionMode();
    data.floorMaster = floorThermostat.master();
    data.floorMotionMode = floorThermostat.motionMode();
    data.floorHeat = floorThermostat.heat();

    const bool floorFresh =
        snapshot.floorValid &&
        argon::elapsedMs(now, snapshot.floorSampleMs) < cfg::FLOOR_STALE_TIMEOUT_MS;
    data.floorValid = floorFresh;
    data.floorTempC = snapshot.floorTempC;
    data.airValid = snapshot.airValid;
    data.airTempC = snapshot.airTempC;
    data.airHumPct = snapshot.airHumPct;

    data.pirRaw = snapshot.pirRaw;
    data.sinceMoveS = light.secondsSinceActivity(now);
    data.uptimeS = now / 1000ULL;
    data.heapBytes = ESP.getFreeHeap();

    char buffer[cfg::TELEMETRY_BUFFER_SIZE];
    formatTelemetry(data, buffer, sizeof(buffer));
    network.publish(mqtt::TELEMETRY_STATE, buffer, false);
}

}  // namespace

void setup() {
    relay.begin();
    pwm.begin();
    Serial.begin(115200);

    pinMode(cfg::PIN_PIR, INPUT);
    sensorBus.begin();

    commandSink.attach(&light, &floorThermostat);
    networkEvents.attach(&network);
    network.begin(nowMs());

    Serial.printf_P(PSTR("[SYS] %s ready\n"), cfg::FW_VERSION);
}

void loop() {
    uint64_t now = nowMs();

    network.update(now);
    // В MQTT-callback время могло уйти вперёд — обновляем now,
    // чтобы не передать контроллерам устаревшую метку.
    now = nowMs();
    sensors.update(now);
    const SensorSnapshot& snapshot = sensors.snapshot();

    if (!snapshot.floorValid) {
        if (lastFloorValid) {
            floorThermostat.onSensorInvalid(now);
            lastFloorValid = false;
        }
    } else {
        lastFloorValid = true;
        if (snapshot.floorSampleSeq != lastFloorSampleSeq) {
            lastFloorSampleSeq = snapshot.floorSampleSeq;
            floorThermostat.onSample(snapshot.floorTempC, snapshot.floorSampleMs);
        }
    }

    if (sensors.takeMotionStarted()) {
        Serial.println(F("[PIR] motion started"));
        statePublisher.setPirMove(true);
        light.onMotion(now);
        floorThermostat.onMotion(now);
    }
    if (sensors.takeMotionStopped()) {
        Serial.println(F("[PIR] motion stopped"));
        statePublisher.setPirMove(false);
    }

    light.update(now);
    floorThermostat.update(now);

    if (statePublisher.hasPending() && network.connected()) {
        statePublisher.flush(network);
    }

    if (argon::elapsedMs(now, lastTelemetryMs) >= cfg::TELEMETRY_INTERVAL_MS) {
        lastTelemetryMs = now;
        publishTelemetry(now, snapshot);
    }

    if (argon::elapsedMs(now, lastSensorLogMs) >= cfg::SENSOR_LOG_INTERVAL_MS) {
        lastSensorLogMs = now;
        Serial.printf_P(PSTR("[SENS] floor=%.1fC raw=%.1fC valid=%d air=%.1fC/%.1f%% valid=%d pir=%d\n"),
                      static_cast<double>(snapshot.floorTempC),
                      static_cast<double>(snapshot.floorLastReadC),
                      static_cast<int>(snapshot.floorValid),
                      static_cast<double>(snapshot.airTempC),
                      static_cast<double>(snapshot.airHumPct),
                      static_cast<int>(snapshot.airValid),
                      static_cast<int>(snapshot.pirRaw));
    }
}

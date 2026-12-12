#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <user_interface.h>

#include <cmath>
#include <cstring>

#include "Config.h"
#include "MqttTopics.h"
#include "NetworkManager.h"
#if __has_include("Secrets.h")
#include "Secrets.h"
#else
#warning "include/Secrets.h not found - using placeholders from Secrets.h.example"
#include "Secrets.h.example"
#endif
#ifndef OTA_PASS
#define OTA_PASS ""
#endif
#include "core/DiagFormatter.h"
#include "core/FloorThermostat.h"
#include "core/LightController.h"
#include "core/RtcState.h"
#include "core/StatePublisher.h"
#include "core/TelemetryFormatter.h"
#include "core/TimeUtils.h"
#include "hal/ArduinoPwm.h"
#include "hal/ArduinoRelay.h"
#include "hal/ArduinoSensors.h"
#include "hal/EspRtcStorage.h"
#include "hal/OtaManager.h"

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
    cfg::FLOOR_USE_TPI,
    cfg::FLOOR_TPI_WINDOW_MS,
    cfg::FLOOR_TPI_MIN_SWITCH_MS,
    cfg::FLOOR_TPI_PROP_BAND_C,
    cfg::FLOOR_RUNAWAY_MARGIN_C,
    cfg::FLOOR_NO_HEAT_TIMEOUT_MS,
    cfg::FLOOR_NO_HEAT_MIN_RISE_C,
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
EspRtcStorage rtcStorage;
OtaManager otaManager;

SerialLightObserver lightObserver;
SerialFloorObserver floorObserver;

LightController light(pwm, lightObserver, kLightConfig, 0);
FloorThermostat floorThermostat(relay, floorObserver, kFloorConfig, 0);

void safeShutdownOutputs() {
    relay.writeRelay(false);
    pwm.writeDuty(0);
}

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
        // Сохраняем пользовательские настройки в RTC (переживут soft-reboot, но не обрыв питания).
        rtc_state::Settings settings{};
        settings.targetTempTenths =
            static_cast<int16_t>(std::lround(floorThermostat.target() * 10.0f));
        settings.lightMotionMode = light.motionMode();
        settings.floorMotionMode = floorThermostat.motionMode();
        (void)rtcStorage.save(settings, true);

        // Безопасное отключение нагрузок перед перезагрузкой.
        safeShutdownOutputs();
    }

private:
    NetworkManager* network_ = nullptr;
};

CommandSink commandSink;
NetworkEvents networkEvents;
NetworkManager network(commandSink, networkEvents, WIFI_SSID, WIFI_PASS, MQTT_USER, MQTT_PASS,
                       cfg::MQTT_CLIENT_ID);

SensorManager sensors(sensorBus, 0, kSensorConfig);

char resetReasonBuf[32] = "unknown";
bool otaStarted = false;
uint32_t maxLoopUs = 0;

uint64_t lastSensorLogMs = 0;
uint32_t lastFloorSampleSeq = 0;
bool lastFloorValid = false;
uint64_t lastTelemetryMs = 0;
uint64_t lastDiagMs = 0;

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

void publishDiag(uint64_t now, const SensorSnapshot& snapshot) {
    DiagData diag{};
    diag.fwVersion = cfg::FW_VERSION;
    diag.resetReason = resetReasonBuf;
    diag.maxLoopUs = maxLoopUs;
    diag.wifiRssi = WiFi.RSSI();
    diag.mqttReconnects = network.reconnectCount();
    diag.dsErrors = snapshot.floorErrorCount;
    diag.amErrors = snapshot.airErrorCount;
    diag.tpiDutyPct = floorThermostat.tpiDutyPct();
    diag.thermalFault = thermalFaultName(floorThermostat.thermalFault());
    diag.uptimeS = now / 1000ULL;
    diag.heapBytes = ESP.getFreeHeap();

    char buffer[cfg::TELEMETRY_BUFFER_SIZE];
    formatDiag(diag, buffer, sizeof(buffer));
    if (network.publish(mqtt::DIAG_STATE, buffer, false)) {
        maxLoopUs = 0;
    }
}

void restoreSettingsAfterWatchdog(uint64_t now) {
    const rst_info* info = ESP.getResetInfoPtr();
    const bool isSoftRestart = info != nullptr && info->reason == REASON_SOFT_RESTART;

    rtc_state::Settings saved{};
    bool wasWatchdog = false;
    if (isSoftRestart && rtcStorage.load(saved, wasWatchdog) && wasWatchdog) {
        const float targetC = static_cast<float>(saved.targetTempTenths) / 10.0f;
        floorThermostat.setTarget(targetC, now);
        light.setMotionMode(saved.lightMotionMode, now);
        floorThermostat.setMotionMode(saved.floorMotionMode, now);
        Serial.printf_P(PSTR("[RTC] restored after watchdog: target=%.1fC lightMD=%d floorMD=%d\n"),
                        static_cast<double>(targetC), static_cast<int>(saved.lightMotionMode),
                        static_cast<int>(saved.floorMotionMode));
    }
    // Всегда очищаем флаг после старта, чтобы внезапный сброс не восстанавливал старое состояние.
    rtcStorage.clear();
}

}  // namespace

void setup() {
    relay.begin();
    pwm.begin();
    Serial.begin(115200);

    // Сохраняем причину перезагрузки один раз на старте (без String в loop()).
    const String reason = ESP.getResetReason();
    std::strncpy(resetReasonBuf, reason.c_str(), sizeof(resetReasonBuf) - 1);
    resetReasonBuf[sizeof(resetReasonBuf) - 1] = '\0';

    pinMode(cfg::PIN_PIR, INPUT);
    sensorBus.begin();

    const uint64_t bootNow = nowMs();
    restoreSettingsAfterWatchdog(bootNow);

    commandSink.attach(&light, &floorThermostat);
    networkEvents.attach(&network);
    network.begin(bootNow);

    Serial.printf_P(PSTR("[SYS] %s ready (reset=%s)\n"), cfg::FW_VERSION, resetReasonBuf);
}

void loop() {
    const uint32_t iterStartUs = micros();
    uint64_t now = nowMs();

    network.update(now);

    // Запускаем OTA один раз после поднятия Wi-Fi, чтобы mDNS и UDP гарантированно связались.
    if (!otaStarted && network.wifiConnected()) {
        otaStarted = true;
        otaManager.begin(cfg::OTA_HOSTNAME, OTA_PASS, safeShutdownOutputs);
    }
    if (otaStarted) {
        otaManager.handle();
    }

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

    if (argon::elapsedMs(now, lastDiagMs) >= cfg::DIAG_INTERVAL_MS) {
        lastDiagMs = now;
        publishDiag(now, snapshot);
    }

    if (argon::elapsedMs(now, lastSensorLogMs) >= cfg::SENSOR_LOG_INTERVAL_MS) {
        lastSensorLogMs = now;
        Serial.printf_P(
            PSTR("[SENS] floor=%.1fC raw=%.1fC valid=%d air=%.1fC/%.1f%% valid=%d pir=%d "
                 "tpi=%u%% fault=%s\n"),
            static_cast<double>(snapshot.floorTempC),
            static_cast<double>(snapshot.floorLastReadC),
            static_cast<int>(snapshot.floorValid),
            static_cast<double>(snapshot.airTempC),
            static_cast<double>(snapshot.airHumPct),
            static_cast<int>(snapshot.airValid),
            static_cast<int>(snapshot.pirRaw),
            static_cast<unsigned>(floorThermostat.tpiDutyPct()),
            thermalFaultName(floorThermostat.thermalFault()));
    }

    const uint32_t iterUs = static_cast<uint32_t>(micros() - iterStartUs);
    if (iterUs > maxLoopUs) {
        maxLoopUs = iterUs;
    }
}

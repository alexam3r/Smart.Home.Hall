#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFiClient.h>

#include <cstdint>

#include "core/MqttRouter.h"
#include "core/StatePublisher.h"

class INetworkEvents {
public:
    virtual ~INetworkEvents() = default;
    virtual void onMqttConnected(bool firstConnect) = 0;
    virtual void onWatchdogReboot() = 0;
};

class NetworkManager : public IMqttPublisher {
public:
    NetworkManager(IMqttCommandSink& sink, INetworkEvents& events, const char* ssid,
                   const char* wifiPassword, const char* mqttUser, const char* mqttPassword,
                   const char* clientId);

    void begin(uint64_t now);
    void update(uint64_t now);

    bool connected();
    bool wifiConnected() const;
    bool publish(const char* topic, const char* payload, bool retained) override;
    uint32_t reconnectCount() const { return reconnectCount_; }

private:
    static void callbackTrampoline(char* topic, byte* payload, unsigned int length);
    void handleMessage(char* topic, byte* payload, unsigned int length);
    void subscribeAll();
    void triggerWatchdogReboot(const char* reason);

    MqttRouter router_;
    INetworkEvents& events_;
    const char* ssid_;
    const char* wifiPassword_;
    const char* mqttUser_;
    const char* mqttPassword_;
    const char* clientId_;

    WiFiClient wifiClient_;
    PubSubClient client_;

    bool wifiWasUp_ = false;
    bool everConnected_ = false;
    bool attempted_ = false;
    bool lost_ = false;
    uint64_t lostAtMs_ = 0;
    uint64_t lastAttemptMs_ = 0;
    uint64_t lastWifiAttemptMs_ = 0;
    uint32_t reconnectCount_ = 0;

    static NetworkManager* instance_;
};

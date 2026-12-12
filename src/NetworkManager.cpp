#include "NetworkManager.h"

#include <ESP8266WiFi.h>

#include <cstring>

#include "Config.h"
#include "MqttTopics.h"
#include "core/TimeUtils.h"

NetworkManager* NetworkManager::instance_ = nullptr;

NetworkManager::NetworkManager(IMqttCommandSink& sink, INetworkEvents& events, const char* ssid,
                               const char* wifiPassword, const char* mqttUser,
                               const char* mqttPassword, const char* clientId)
    : router_(sink),
      events_(events),
      ssid_(ssid),
      wifiPassword_(wifiPassword),
      mqttUser_(mqttUser),
      mqttPassword_(mqttPassword),
      clientId_(clientId),
      client_(wifiClient_) {}

void NetworkManager::begin(uint64_t now) {
    instance_ = this;

    // Не переписываем Flash на каждом старте и разрешаем SDK авто-переподключение.
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    // Задаём DHCP Option 12 (Active Host Name на роутере) строго до WiFi.begin().
    (void)WiFi.hostname(cfg::WIFI_HOSTNAME);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid_, wifiPassword_);
    lastWifiAttemptMs_ = now;

    client_.setCallback(callbackTrampoline);
    if (!client_.setBufferSize(cfg::TELEMETRY_BUFFER_SIZE)) {
        Serial.println(F("[NET] MQTT buffer allocation failed"));
    }
    // 2 секунды — безопасно ниже порога SW WDT ESP8266 (~3.2 с).
    client_.setSocketTimeout(cfg::MQTT_SOCKET_TIMEOUT_S);
    wifiClient_.setTimeout(2000);

    Serial.println(F("[NET] WiFi connecting..."));
}

void NetworkManager::update(uint64_t now) {
    client_.loop();

    const bool wifiUp = WiFi.status() == WL_CONNECTED;

    if (wifiUp && !wifiWasUp_) {
        wifiWasUp_ = true;
        Serial.printf("[NET] WiFi connected IP=%s GW=%s RSSI=%d host=%s\n",
                      WiFi.localIP().toString().c_str(),
                      WiFi.gatewayIP().toString().c_str(),
                      WiFi.RSSI(),
                      WiFi.hostname().c_str());
    } else if (!wifiUp && wifiWasUp_) {
        wifiWasUp_ = false;
        Serial.println(F("[NET] WiFi connection lost"));
    }

    if (!wifiUp) {
        if (!lost_) {
            lost_ = true;
            lostAtMs_ = now;
        }
        if (argon::elapsedMs(now, lostAtMs_) >= cfg::MQTT_LOST_REBOOT_MS) {
            triggerWatchdogReboot("WiFi");
        }
        // Не дёргаем WiFi.reconnect() слишком часто, чтобы не рвать WPA2/DHCP.
        if (argon::elapsedMs(now, lastWifiAttemptMs_) >= cfg::WIFI_RECONNECT_MS) {
            lastWifiAttemptMs_ = now;
            Serial.println(F("[NET] WiFi reconnect attempt"));
            WiFi.reconnect();
        }
        return;
    }

    if (!client_.connected()) {
        if (!lost_) {
            lost_ = true;
            lostAtMs_ = now;
        }
        if (argon::elapsedMs(now, lostAtMs_) >= cfg::MQTT_LOST_REBOOT_MS) {
            triggerWatchdogReboot("MQTT");
        }
        if (!attempted_ || argon::elapsedMs(now, lastAttemptMs_) >= cfg::MQTT_RETRY_MS) {
            const IPAddress gw = WiFi.gatewayIP();
            if (gw == IPAddress(0, 0, 0, 0)) {
                return;
            }
            attempted_ = true;
            lastAttemptMs_ = now;

            client_.setServer(gw, cfg::MQTT_PORT);
            Serial.printf("[NET] MQTT connect %s:%u... ", gw.toString().c_str(),
                          static_cast<unsigned>(cfg::MQTT_PORT));
            if (client_.connect(clientId_, mqttUser_, mqttPassword_, mqtt::AVAILABILITY, 0, true,
                                "offline")) {
                Serial.println(F("OK"));
                lost_ = false;
                client_.publish(mqtt::AVAILABILITY, "online", true);
                const bool firstConnect = !everConnected_;
                everConnected_ = true;
                if (!firstConnect) {
                    ++reconnectCount_;
                }
                // Сначала публикуем актуальные состояния, и только затем подписываемся.
                events_.onMqttConnected(firstConnect);
                subscribeAll();
            } else {
                Serial.printf("FAILED (rc=%d)\n", client_.state());
            }
        }
    } else {
        lost_ = false;
    }
}

bool NetworkManager::connected() {
    return WiFi.status() == WL_CONNECTED && client_.connected();
}

bool NetworkManager::wifiConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

bool NetworkManager::publish(const char* topic, const char* payload, bool retained) {
    if (!client_.connected()) {
        return false;
    }
    return client_.publish(topic, payload, retained);
}

void NetworkManager::callbackTrampoline(char* topic, byte* payload, unsigned int length) {
    if (instance_ != nullptr) {
        instance_->handleMessage(topic, payload, length);
    }
}

void NetworkManager::handleMessage(char* topic, byte* payload, unsigned int length) {
    char preview[32] = {0};
    const unsigned int copyLen = length < sizeof(preview) - 1 ? length : sizeof(preview) - 1;
    if (payload != nullptr && copyLen > 0) {
        std::memcpy(preview, payload, copyLen);
    }
    Serial.printf("[MQTT] RX [%s] : %s\n", topic != nullptr ? topic : "", preview);

    // Вся валидация и маршрутизация — в чистом MqttRouter; publish() здесь не вызывается.
    if (!router_.dispatch(topic, payload, length)) {
        Serial.printf("[MQTT] ignored invalid payload on [%s]\n", topic != nullptr ? topic : "");
    }
}

void NetworkManager::subscribeAll() {
    client_.subscribe(mqtt::LIGHT_CMD);
    client_.subscribe(mqtt::LIGHT_BRIGHTNESS_CMD);
    client_.subscribe(mqtt::LIGHT_MOTION_CMD);
    client_.subscribe(mqtt::FLOOR_CMD);
    client_.subscribe(mqtt::FLOOR_MOTION_CMD);
    client_.subscribe(mqtt::FLOOR_TARGET_CMD);
}

void NetworkManager::triggerWatchdogReboot(const char* reason) {
    Serial.printf("[NET] Watchdog 5m reboot (%s)\n", reason);
    events_.onWatchdogReboot();
    Serial.flush();
    delay(50);
    ESP.restart();
}

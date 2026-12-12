#include "hal/OtaManager.h"

#include <Arduino.h>
#include <ArduinoOTA.h>

void OtaManager::begin(const char* hostname, const char* password, ShutdownCallback onSafeShutdown) {
    if (password == nullptr || password[0] == '\0') {
        Serial.println(F("[OTA] disabled: OTA_PASS not set in Secrets.h"));
        enabled_ = false;
        return;
    }

    if (hostname != nullptr && hostname[0] != '\0') {
        ArduinoOTA.setHostname(hostname);
    }
    ArduinoOTA.setPassword(password);

    ArduinoOTA.onStart([onSafeShutdown]() {
        if (onSafeShutdown != nullptr) {
            onSafeShutdown();
        }
        Serial.println(F("[OTA] start"));
    });

    ArduinoOTA.onEnd([]() {
        Serial.println(F("[OTA] done"));
    });

    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("[OTA] error=%u\n", static_cast<unsigned>(error));
    });

    ArduinoOTA.begin();
    enabled_ = true;
    Serial.printf("[OTA] ready host=%s\n",
                  (hostname != nullptr && hostname[0] != '\0') ? hostname : "default");
}

void OtaManager::handle() {
    if (enabled_) {
        ArduinoOTA.handle();
    }
}

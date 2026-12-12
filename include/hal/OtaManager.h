#pragma once

class OtaManager {
public:
    using ShutdownCallback = void (*)();

    // Настраивает ArduinoOTA; при пустом пароле оставляет OTA выключенным.
    void begin(const char* hostname, const char* password, ShutdownCallback onSafeShutdown);
    void handle();
    bool enabled() const { return enabled_; }

private:
    bool enabled_ = false;
};

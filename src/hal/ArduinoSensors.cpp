#include "hal/ArduinoSensors.h"

#include <Arduino.h>
#include <Wire.h>

#include "Config.h"

ArduinoSensors::ArduinoSensors()
    : oneWire_(cfg::PIN_DS18B20), floorSensors_(&oneWire_) {}

void ArduinoSensors::begin() {
    Wire.begin(cfg::PIN_SDA, cfg::PIN_SCL);
    Wire.setClock(100000);

    floorSensors_.begin();
    // Преобразование запускается отдельно, ожидание — в SensorManager.
    floorSensors_.setWaitForConversion(false);
    scanFloorAddress();
    Serial.printf("[SENS] DS18B20 devices=%u cached=%d\n", floorSensors_.getDeviceCount(),
                  static_cast<int>(hasFloorAddr_));
}

void ArduinoSensors::scanFloorAddress() {
    hasFloorAddr_ = floorSensors_.getAddress(floorAddr_, 0);
}

void ArduinoSensors::requestFloorConversion() {
    if (!hasFloorAddr_) {
        floorSensors_.begin();
        floorSensors_.setWaitForConversion(false);
        scanFloorAddress();
    }
    floorSensors_.requestTemperatures();
}

bool ArduinoSensors::isFloorConversionReady() {
    return floorSensors_.isConversionComplete();
}

float ArduinoSensors::readFloorTempC() {
    if (!hasFloorAddr_) {
        return DEVICE_DISCONNECTED_C;
    }
    const float tempC = floorSensors_.getTempC(floorAddr_);
    if (tempC == DEVICE_DISCONNECTED_C) {
        // При потере связи сбросим кэш, чтобы пересканировать шину при следующем цикле.
        hasFloorAddr_ = false;
    }
    return tempC;
}

void ArduinoSensors::startAirRead(uint64_t now) {
    am2320_.start(now);
}

AirReadStatus ArduinoSensors::pollAirRead(uint64_t now, float& tempC, float& humPct) {
    switch (am2320_.poll(now, tempC, humPct)) {
        case Am2320Status::Ready:
            return AirReadStatus::Ready;
        case Am2320Status::Pending:
            return AirReadStatus::Pending;
        case Am2320Status::Idle:
        case Am2320Status::Error:
        default:
            return AirReadStatus::Error;
    }
}

bool ArduinoSensors::readPir() {
    return digitalRead(cfg::PIN_PIR) == HIGH;
}

#pragma once

#include <DallasTemperature.h>
#include <OneWire.h>

#include "core/SensorManager.h"
#include "hal/Am2320Driver.h"

class ArduinoSensors : public ISensorBus {
public:
    ArduinoSensors();

    void begin();

    void requestFloorConversion() override;
    bool isFloorConversionReady() override;
    float readFloorTempC() override;
    void startAirRead(uint64_t now) override;
    AirReadStatus pollAirRead(uint64_t now, float& tempC, float& humPct) override;
    bool readPir() override;

private:
    void scanFloorAddress();

    OneWire oneWire_;
    DallasTemperature floorSensors_;
    DeviceAddress floorAddr_{};
    bool hasFloorAddr_ = false;
    Am2320Driver am2320_;
};

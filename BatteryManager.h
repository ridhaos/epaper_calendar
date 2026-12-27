
#ifndef _BATTERY_MANAGER_H_
#define _BATTERY_MANAGER_H_

#include <Arduino.h>

struct BatteryData
{
    float voltage;
    float usbVoltage;

    uint8_t percentage;
    uint16_t remainingCapacity;

    bool usbConnected;
    bool valid;
};

class BatteryManager
{
public:

    void begin();

    bool update();

    BatteryData getBatteryData() const;

    bool isLowBattery() const;

private:

    BatteryData battery{};

    float readADCVoltage(uint8_t pin);

    float readBatteryVoltage();

    float readUSBVoltage();

    uint8_t calculatePercentage(float voltage);

    bool detectUSB(float voltage);

};

#endif

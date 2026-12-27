
#include "BatteryManager.h"
#include "Config.h"
#include <math.h>

/*
 * Battery State of Charge lookup table
 */

struct BatteryLevel
{
    float voltage;
    uint8_t percentage;
};

static const BatteryLevel batteryTable[] =
{
    {BAT_MIN_VOLTAGE,   0},
    {3.50f,             5},
    {3.60f,            10},
    {3.68f,            20},
    {3.73f,            30},
    {3.77f,            40},
    {3.80f,            50},
    {3.85f,            60},
    {3.92f,            70},
    {3.98f,            80},
    {4.08f,            90},
    {BAT_MAX_VOLTAGE, 100}
};


/*
 * Initialize battery monitoring hardware
 */

void BatteryManager::begin()
{
    battery = {};

    pinMode(BAT_ADC_PIN, INPUT);
    pinMode(USB_ADC_PIN, INPUT);

    analogReadResolution(12);

    analogSetPinAttenuation(BAT_ADC_PIN, ADC_11db);
    analogSetPinAttenuation(USB_ADC_PIN, ADC_11db);

    // Allow the voltage divider capacitor to settle
    delay(1500);

    DEBUG_PRINTLN("BatteryManager initialized");
}


/*
 * Read averaged ADC voltage in volts
 */

float BatteryManager::readADCVoltage(uint8_t pin)
{
    uint32_t sum = 0;

    // Discard initial conversion after channel selection
    analogReadMilliVolts(pin);

    for (uint8_t i = 0; i < BAT_ADC_SAMPLES; i++)
    {
        sum += analogReadMilliVolts(pin);

        delay(BAT_ADC_DELAY_MS);
    }

    return sum / (float)BAT_ADC_SAMPLES / 1000.0f;
}


/*
 * Reconstruct actual battery voltage
 */

float BatteryManager::readBatteryVoltage()
{
    float adcVoltage = readADCVoltage(BAT_ADC_PIN);

    const float dividerRatio =
        (BAT_R1_OHM + BAT_R2_OHM) / BAT_R2_OHM;

    float voltage = adcVoltage * dividerRatio;

    voltage = voltage * BAT_CALIBRATION_GAIN
                      + BAT_CALIBRATION_OFFSET;

    return voltage;
}


/*
 * Reconstruct actual USB voltage
 */

float BatteryManager::readUSBVoltage()
{
    float adcVoltage = readADCVoltage(USB_ADC_PIN);

    const float dividerRatio =
        (USB_R1_OHM + USB_R2_OHM) / USB_R2_OHM;

    return adcVoltage * dividerRatio;
}


/*
 * Detect USB power presence
 */

bool BatteryManager::detectUSB(float voltage)
{
    return voltage >= USB_DETECT_THRESHOLD;
}


/*
 * Calculate battery percentage
 * using linear interpolation
 */

uint8_t BatteryManager::calculatePercentage(float voltage)
{
    const size_t count =
        sizeof(batteryTable) / sizeof(batteryTable[0]);

    if (voltage <= batteryTable[0].voltage)
        return 0;

    if (voltage >= batteryTable[count - 1].voltage)
        return 100;

    for (size_t i = 1; i < count; i++)
    {
        if (voltage <= batteryTable[i].voltage)
        {
            float v1 = batteryTable[i - 1].voltage;
            float v2 = batteryTable[i].voltage;

            float p1 = batteryTable[i - 1].percentage;
            float p2 = batteryTable[i].percentage;

            float percentage =
                p1 + (voltage - v1) *
                (p2 - p1) / (v2 - v1);

            return (uint8_t)roundf(percentage);
        }
    }

    return 0;
}


/*
 * Update all battery information
 */

bool BatteryManager::update()
{
    battery.voltage = readBatteryVoltage();

    battery.usbVoltage = readUSBVoltage();

    battery.usbConnected =
        detectUSB(battery.usbVoltage);

    // Plausibility check, not a battery safety mechanism
    battery.valid =
        isfinite(battery.voltage) &&
        battery.voltage >= 2.5f &&
        battery.voltage <= 4.3f;

    if (!battery.valid)
    {
        battery.percentage = 0;
        battery.remainingCapacity = 0;

        DEBUG_PRINTLN("Invalid battery measurement");

        return false;
    }

    battery.percentage =
        calculatePercentage(battery.voltage);

    battery.remainingCapacity =
        (BAT_CAPACITY_MAH * battery.percentage) / 100;

    return true;
}


/*
 * Return latest battery information
 */

BatteryData BatteryManager::getBatteryData() const
{
    return battery;
}

/*
* Check Low Level Battery
*/
bool BatteryManager::isLowBattery() const
{
    return battery.valid && !battery.usbConnected && battery.voltage <= 3.3;
}


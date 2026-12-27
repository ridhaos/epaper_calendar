
#include "DisplayManager.h"
#include "ApiManager.h"
#include "BatteryManager.h"
#include "WifiManagerCalendar.h"
#include "Config.h"

RTC_DATA_ATTR int bootCount = 0;

DisplayManager display;
ApiManager api;
BatteryManager batteryManager;
WifiManagerCalendar network;

bool checkLowBattery()
{
    if (!batteryManager.isLowBattery())
        return false;

    // Confirmation après un petit délai
    delay(1000);
    batteryManager.update();

    BatteryData data =
        batteryManager.getBatteryData();

    if (!batteryManager.isLowBattery())
        return false;


    display.drawLowBatteryScreen(
        data.voltage,
        data.percentage
    );

    // Pas de connexion Wi-Fi inutile
    network.disconnect();

    // Nouvelle vérification dans une heure
    esp_sleep_enable_timer_wakeup(
        (uint64_t)TIME_TO_SLEEP *
        1000000ULL
    );

    Serial.flush();
    esp_deep_sleep_start();

    return true; // Normalement jamais atteint
}

void updateDashBoard()
{
    bool weatherOk = api.updateWeather();
    bool prayerOk = api.updatePrayerAndHijri();

    WeatherData weather = api.getWeather();
    DateTimeData date = api.getDateTime();
    PrayerData prayer = api.getPrayerData();
    HijriData hijri = api.getHijriData();
    batteryManager.update();

    BatteryData battery =
        batteryManager.getBatteryData();

    if (date.valid && weatherOk && prayerOk)
    {
        display.drawCalender(
            weather,
            date,
            prayer,
            hijri
        );

        display.sleep();
    }
    else
    {
        DEBUG_PRINTLN("Dashboard update failed");
    }
}


void setup()
{
    DEBUG_BEGIN(115200);

    delay(1000);

    bootCount++;

    DEBUG_PRINTF("Boot count: %d\n", bootCount);

    // Initialize battery management
    batteryManager.begin();
    batteryManager.update();

    // Initialize display
    display.begin();

    // Check Low Battery
    // Vérification prioritaire de la batterie
    checkLowBattery();

    // Uncomment only to test QR configuration
    // network.resetSettings();

    // Connect to Wi-Fi or display configuration QR
    if (!network.connectWiFi(display))
    {
        DEBUG_PRINTLN("WiFi connection failed");

        network.disconnect();

        return;
    }

    // Synchronize date and time
    if (!api.syncDateTime())
    {
        DEBUG_PRINTLN("NTP synchronization failed");

        network.disconnect();

        return;
    }

    // Display our existing calendar
    updateDashBoard();

    // Disable Wi-Fi
    network.disconnect();

    // Deep sleep disabled during validation
    // esp_sleep_enable_timer_wakeup(
    //     TIME_TO_SLEEP * US_TO_S_FACTOR
    // );
    // esp_deep_sleep_start();
}


void loop()
{
}

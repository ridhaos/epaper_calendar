
#include "DisplayManager.h"
#include "ApiManager.h"
#include "BatteryManager.h"
#include "WifiManagerCalendar.h"
#include "Config.h"
#include "ReadingManager.h"
#include "ReadingPower.h"
#include <WiFi.h>

RTC_DATA_ATTR int bootCount = 0;

DisplayManager display;
ApiManager api;
BatteryManager batteryManager;
WifiManagerCalendar network;
ReadingManager readingManager;


// Connexion uniquement aux identifiants
// sauvegardés, sans portail de configuration.
bool connectSavedWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin();

    uint32_t start = millis();

    while (WiFi.status() != WL_CONNECTED)
    {
        if (millis() - start >= 12000)
            return false;

        delay(200);
    }
    return true;
}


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

bool updateDashBoard()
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
        return true;
    }
    else
    {
        DEBUG_PRINTLN("Dashboard update failed");
        return false;
    }
}

// Affichage du contenu aléatoire
void showReading()
{
    ReadingContent content;

    if (connectSavedWiFi())
    {
        readingManager.fetchRandom(content);
    }

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    // Secours lorsque les API sont indisponibles.
    if (!content.valid)
    {
        content.text =
            "وَقُل رَّبِّ زِدْنِي عِلْمًا";

        content.source =
            "سورة طه، الآية ١١٤";

        content.category =
            "آية قرآنية";

        content.valid = true;
    }

    display.drawReadingScreen(content);

    // Lecture visible pendant 60 min.
    ReadingPower::sleepReading();
}

// Affichage normal du calendrier
void showCalendar()
{
    Serial.println("MODE CALENDRIER");

    bool success = false;

    // WiFiManager est utilisé normalement
    // pour conserver le QR de configuration.
    if (network.connectWiFi(display))
    {
        if (api.syncDateTime())
        {
            success = updateDashBoard();
        }
    }

    network.disconnect();

    if (!success)
    {
        Serial.println(
            "Echec mise a jour calendrier"
        );
    }

    ReadingPower::sleepCalendar(
        success
          ? CALENDAR_REFRESH_SECONDS
          : WIFI_RETRY_SECONDS
    );
}


void setup()
{
    DEBUG_BEGIN(115200);

    delay(1000);

    // Use External Ant
    pinMode(3, OUTPUT);
    digitalWrite(3, LOW);
    pinMode(14, OUTPUT);
    digitalWrite(14, HIGH);
    

    bootCount++;

    DEBUG_PRINTF("Boot count: %d\n", bootCount);

     // Initialisation du bouton
    ReadingPower::begin();

    // Déterminer le type de réveil
    ReadingPower::Action action = ReadingPower::getNextAction();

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

    if (action == ReadingPower::Action::READING)
    {
        showReading();
    }
    else
    {
        showCalendar();
    }

    // Deep sleep disabled during validation
    // esp_sleep_enable_timer_wakeup(
    //     TIME_TO_SLEEP * US_TO_S_FACTOR
    // );
    // esp_deep_sleep_start();
}


void loop()
{
}

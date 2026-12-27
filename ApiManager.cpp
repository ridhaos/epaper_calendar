#include <cstdio>

#include "ApiManager.h"
#include "Config.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// --------------------------------------------------
// Wi-Fi connection
// --------------------------------------------------

bool ApiManager::connectWiFi()
{
    DEBUG_PRINTLN("Connecting to WiFi...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long start = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - start < 20000)
    {
        delay(500);
        DEBUG_PRINT(".");
    }

    if (WiFi.status() != WL_CONNECTED)
    {
        DEBUG_PRINTLN("\nWiFi connection failed");
        return false;
    }

    DEBUG_PRINTLN("\nWiFi connected!");
    DEBUG_PRINT("IP address: ");
    DEBUG_PRINTLN(WiFi.localIP());

    return true;
}

// --------------------------------------------------
// NTP date and time synchronisation
// --------------------------------------------------

bool ApiManager::syncDateTime()
{
    DEBUG_PRINTLN("Synchronising time with NTP...");

    // France timezone, including automatic summer/winter time
    configTzTime(
        "CET-1CEST,M3.5.0,M10.5.0/3",
        "pool.ntp.org",
        "time.google.com"
    );

    struct tm timeInfo;

    if (!getLocalTime(&timeInfo, 15000))
    {
        DEBUG_PRINTLN("NTP synchronisation failed");
        dateTime.valid = false;
        return false;
    }

    updateLocalDateTime();

    DEBUG_PRINTLN("NTP synchronisation successful");

    return true;
}

// --------------------------------------------------
// Update local date from ESP32 system clock
// --------------------------------------------------

void ApiManager::updateLocalDateTime()
{
    struct tm timeInfo;

    if (!getLocalTime(&timeInfo))
    {
        dateTime.valid = false;
        return;
    }

    const char* weekdays[] = {
        "Sunday",
        "Monday",
        "Tuesday",
        "Wednesday",
        "Thursday",
        "Friday",
        "Saturday"
    };

    dateTime.day = timeInfo.tm_mday;
    dateTime.month = timeInfo.tm_mon + 1;
    dateTime.year = timeInfo.tm_year + 1900;

    // 0 = Sunday, 1 = Monday, ..., 6 = Saturday
    dateTime.weekday = timeInfo.tm_wday;
    dateTime.weekdayName = weekdays[timeInfo.tm_wday];

    dateTime.valid = true;
}

// --------------------------------------------------
// OpenWeatherMap current weather request
// --------------------------------------------------

bool ApiManager::updateWeather()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        DEBUG_PRINTLN("Weather request failed: WiFi disconnected");
        weather.valid = false;
        return false;
    }

    WiFiClientSecure client;

    // Prototype only: accepts any server certificate.
    // We will replace this with certificate validation later.
    client.setInsecure();

    HTTPClient http;

    String url =
        "https://api.openweathermap.org/data/2.5/weather?lat=" +
        String(LATITUDE_POS, 4) +
        "&lon=" +
        String(LONGITUDE_POS, 4) +
        "&units=metric&appid=" +
        String(WEATHER_API_KEY);

    DEBUG_PRINTLN("Requesting weather data...");

    if (!http.begin(client, url))
    {
        DEBUG_PRINTLN("Could not initialise HTTP connection");
        weather.valid = false;
        return false;
    }

    int httpCode = http.GET();

    if (httpCode != HTTP_CODE_OK)
    {
        DEBUG_PRINT("Weather HTTP error: ");
        DEBUG_PRINTLN(httpCode);

        http.end();
        weather.valid = false;
        return false;
    }

    String payload = http.getString();

    http.end();

    // Parse JSON response
    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, payload);

    if (error)
    {
        DEBUG_PRINT("JSON parsing failed: ");
        DEBUG_PRINTLN(error.c_str());

        weather.valid = false;
        return false;
    }

    // Extract values
    weather.temperature = doc["main"]["temp"] | 0.0;
    weather.minTemperature = doc["main"]["temp_min"] | 0.0;
    weather.maxTemperature = doc["main"]["temp_max"] | 0.0;

    weather.humidity = doc["main"]["humidity"] | 0;

    weather.id = doc["weather"]["id"] | 0;

    weather.description = doc["weather"][0]["description"] | "Unknown";

    weather.iconCode = doc["weather"][0]["icon"] | "0";

    weather.city = doc["name"] | "Unknown";

    weather.valid = true;

    DEBUG_PRINTLN("Weather received successfully");

    return true;
}

bool ApiManager::updatePrayerAndHijri()
{
  if(WiFi.status() != WL_CONNECTED){
    DEBUG_PRINTLN("AlAdhan: Wifi disconnected");
    prayer.valid = false;
    hijri.valid = false;
    return false;
  }

  // Get current local Date From ES32 clock
  struct tm timeInfo;

  if(!getLocalTime(&timeInfo))
  {
    DEBUG_PRINTLN("ALAdhan: system date unvailable");
    prayer.valid = false;
    hijri.valid = false;

    return false;
  }

  // AlAdhan expects DD-MM-YYYY
  char dateBuffer[11];
  snprintf(dateBuffer, sizeof(dateBuffer), "%02d-%02d-%04d", timeInfo.tm_mday, timeInfo.tm_mon + 1, timeInfo.tm_year + 1900);
  
  // Build API Url
  String url = 
    "https://api.aladhan.com/v1/timings/" +
    String(dateBuffer) +
    "?latitude="+LATITUDE_POS+
    "&longitude="+LONGITUDE_POS+
    "&method="+ String(PRAYER_METHOD) + 
    "&school="+ String(PRAYER_SCHOOL)+
    "&timezonestring="+ String(PRAYER_TIMEZONE)+
    "&calendarMethod="+ String(HIJRI_CALENDAR_METHOD)+
    "&adjustment="+ String(HIJRI_ADJUSTMENT)+
    "&iso8601=false";

    DEBUG_PRINTLN("Requesting AlAdhan data...");
    DEBUG_PRINTLN("url");

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    if(!http.begin(client, url)){
        DEBUG_PRINTLN("AlAdhan HTTP Initialisation failed...");

        prayer.valid = false;
        hijri.valid = false;
        return false;
    }

    int httpCode = http.GET();

    if(httpCode != HTTP_CODE_OK){
        DEBUG_PRINT("AlAdhan HTTP error: ");
        DEBUG_PRINTLN(httpCode);

        http.end();

        prayer.valid = false;
        hijri.valid = false;
        return false;
    }

    String payload = http.getString();
    http.end();

    // Parse JSON

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);

    if(error){
        DEBUG_PRINT("AlAdhan JSON error: ");
        DEBUG_PRINTLN(error.c_str());

        prayer.valid = false;
        hijri.valid = false;
        return false;
    }

    // Check API response status
    if(doc["code"] != 200){
        DEBUG_PRINTLN("AlAdhan returner an API error");
        prayer.valid = false;
        hijri.valid = false;
        return false;
    }


    // Extract prayer time
    JsonObject timings = doc["data"]["timings"];

    prayer.fajr         = timings["Fajr"] | "";
    prayer.sunrise      = timings["Sunrise"] | "";
    prayer.dhuhr        = timings["Dhuhr"] | "";
    prayer.asr          = timings["Asr"] | "";
    prayer.maghrib      = timings["Maghrib"] | "";
    prayer.isha         = timings["Isha"] | "";
            
    // Extract Hijri Calendar Data
    JsonObject hijriDate = doc["data"]["date"]["hijri"];
    hijri.day           =   hijriDate["day"] | "";
    hijri.monthArabic   =   hijriDate["month"]["ar"] | "";
    hijri.year          =   hijriDate["year"] | "";
    hijri.weekdayArabic =   hijriDate["weekday"]["ar"] | "";

    // mark data valid only if essential fields exist
    prayer.valid =  prayer.fajr.length() > 0 &&
                    prayer.sunrise.length() > 0 &&
                    prayer.dhuhr.length() > 0 &&
                    prayer.asr.length() > 0 &&
                    prayer.maghrib.length() > 0 &&
                    prayer.isha.length() > 0;
    
    hijri.valid =   hijri.day.length() > 0 &&
                    hijri.monthArabic.length() > 0 &&
                    hijri.year.length() > 0;
    
    if(!prayer.valid || !hijri.valid)
    {
        DEBUG_PRINTLN("ALAdhan response is missing");
        return false;
    }
    
    DEBUG_PRINTLN("AlAdhan data receive Successfully...");
    return true;
}

PrayerData ApiManager::getPrayerData()
{
    return prayer;
}

HijriData ApiManager::getHijriData()
{
    return hijri;
}

// --------------------------------------------------
// Data accessors
// --------------------------------------------------

WeatherData ApiManager::getWeather()
{
    return weather;
}

DateTimeData ApiManager::getDateTime()
{
    updateLocalDateTime();
    return dateTime;
}

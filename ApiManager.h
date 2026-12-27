
#ifndef API_MANAGER_H
#define API_MANAGER_H

#include <Arduino.h>
#include <time.h>

// Data will be returned by AlaDHAN api
struct PrayerData {
    String fajr;
    String sunrise;
    String dhuhr;
    String asr;
    String maghrib;
    String isha;

    bool valid;
};

struct HijriData {
    String day;
    String monthArabic;
    String year;
    String weekdayArabic;

    bool valid;
};

// Data returned by the weather service
struct WeatherData {
    float temperature;
    float minTemperature;
    float maxTemperature;
    int id;
    int humidity;
    String iconCode;
    String description;
    String city;
    bool valid;
};

// Date and time obtained from NTP
struct DateTimeData {
    int day;
    int month;
    int year;
    int weekday;

    String weekdayName;
    bool valid;
};

class ApiManager {
public:
    bool connectWiFi();
    bool syncDateTime();
    bool updateWeather();

    WeatherData getWeather();
    DateTimeData getDateTime();

    bool updatePrayerAndHijri();

    PrayerData getPrayerData();
    HijriData getHijriData();

private:
    WeatherData weather;
    DateTimeData dateTime;
    PrayerData prayer;
    HijriData hijri;

    void updateLocalDateTime();
};

#endif

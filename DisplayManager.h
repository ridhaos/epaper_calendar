#ifndef _DISPLAY_MANAGER_H_
#define _DISPLAY_MANAGER_H_

#include <Arduino.h>
#include <time.h>
#include <math.h>
#include "ApiManager.h"
#include <qrcode.h>

struct ReadingContent;

class DisplayManager {
  public:
    
    // Init Hardware and Display
    void begin();

    // Clear display to white
    void clear();

    // Draw Calendar
    void drawCalender(
      const WeatherData& weather,
      const DateTimeData& date,
      const PrayerData& prayer,
      const HijriData& hijri
    );

    // Put Display into sleep mode
    void sleep();

    // Get Display dimensions
    uint16_t width();
    uint16_t height();

    void drawWeatherIcon();
    void drawLowBatteryScreen(float voltage, uint8_t percentage);
    void drawWiFiConfigScreen(const String& wifiQRCode, const String& ssid, const String& ip);

    // Draw Page with Quotes
    void drawReadingScreen(const ReadingContent& content);


  private:

    static int16_t qrX;
    static int16_t qrY;
    static uint8_t qrScale;

    void drawMoonPhase(float phase);
    void drawHeader(const DateTimeData& date, const HijriData& hijri);
    void drawDatePanels(const DateTimeData& date, const HijriData& hijri);
    void drawWeatherPanel(const WeatherData& weather);
    void drawPrayerTable(const PrayerData& prayer);
    static void qrCodeCallback(esp_qrcode_handle_t qrcode);
    void drawQRCode(const String& content, int16_t x, int16_t y, uint8_t scale);
};

#endif
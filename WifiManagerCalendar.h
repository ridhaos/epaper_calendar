
#ifndef WIFI_MANAGER_CALENDAR_H
#define WIFI_MANAGER_CALENDAR_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>

#include "DisplayManager.h"

class WifiManagerCalendar
{
public:

    bool connectWiFi(DisplayManager& display);

    bool isConnected() const;

    void disconnect();

    void resetSettings();

private:

    WiFiManager wm;

    String generateWiFiQRCode(const String& ssid);

    void configModeCallback(WiFiManager* manager, DisplayManager& display
    );
};

#endif
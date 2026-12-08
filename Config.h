#ifndef _CONFIG_H_
#define _CONFIG_H_

/*
* Epaper Pin Pad configuration
*/

// PIN ESP32C6 Pin out
#define EPD_CS    D2    // CS
#define EPD_DC    D3    // D/C
#define EPD_RES   D4    // RES
#define EPD_BUSY  D5    // BUSY

// Display orientation
#define DISPLAY_ROTATION  0

// Serial debugging
#define SERIAL_BAUDRATE 115200


// Wi-Fi credentials
#define WIFI_SSID       "YOUR_WIFI_NAME"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

// OpenWeatherMap
#define WEATHER_API_KEY "YOUR_OPENWEATHER_API_KEY"

// Antibes, France
#define WEATHER_LAT     000000
#define WEATHER_LON     000000

// Weather refresh interval
#define WEATHER_UPDATE_INTERVAL 600000UL

#endif
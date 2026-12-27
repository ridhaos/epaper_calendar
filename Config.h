#ifndef _CONFIG_H_
#define _CONFIG_H_


// Comment out the line below to disable all Serial debug messages
#define DEBUG 0

#if DEBUG
  #define DEBUG_BEGIN(baud) Serial.begin(baud)
  #define DEBUG_PRINT(...)    Serial.print(__VA_ARGS__)
  #define DEBUG_PRINTLN(...)  Serial.println(__VA_ARGS__)
  #define DEBUG_PRINTF(...)  Serial.printf(__VA_ARGS__)
#else
  #define DEBUG_BEGIN(baud)
  #define DEBUG_PRINT(...)
  #define DEBUG_PRINTLN(...)
  #define DEBUG_PRINTF(...)
#endif

/*
 * Wi-Fi Configuration
 */

#define AP_SSID                 "Yawmia_Arbi_ridhaos"
#define AP_PASSWORD             "ridhaos123"

#define AP_IP_ADDRESS           "192.168.4.1"

#define WIFI_CONNECT_TIMEOUT_S  15
#define WIFI_PORTAL_TIMEOUT_S   500

/*
 * QR Code Configuration
 */

#define QR_VERSION              4
#define QR_MODULE_SIZE          4
#define QR_QUIET_ZONE           4

/*
* Configure Hour deepsleep
*/

#define US_TO_S_FACTOR  1000000ULL // micro Second to Second factor
#define TIME_TO_SLEEP   3600       //TIME ESP32 will go to sleep

/*
* Epaper Pin Pad configuration
*/

// PIN ESP32C6 Pin out
#define USB_ADC_PIN           D0    // ADC Pin
#define BAT_ADC_PIN           D1    // Bat ADC 
#define READING_BUTTON_PIN    D2    // Read Button
#define EPD_DC                D3    // D/C
#define EPD_RES               D4    // RES
#define EPD_BUSY              D5    // BUSY
#define EPD_CS                D6    // CS


// Display orientation
#define DISPLAY_ROTATION  0

// Serial debugging
#define SERIAL_BAUDRATE 115200


// Wi-Fi credentials
#define WIFI_SSID       ""
#define WIFI_PASSWORD   ""

// OpenWeatherMap
#define WEATHER_API_KEY "YOUR_WEATHER_API_KEY"

// Antibes, France
#define LATITUDE_POS     43.5804
#define LONGITUDE_POS     7.1251

// Weather refresh interval
#define WEATHER_UPDATE_INTERVAL 600000UL

#define PRAYER_METHOD         12
#define PRAYER_SCHOOL         0

// For Hijri API
#define PRAYER_TIMEZONE       "Europe/Paris"
#define HIJRI_CALENDAR_METHOD "HJCoSA"
#define HIJRI_ADJUSTMENT      0


// For Battery Charger
#define BAT_CAPACITY_MAH      1500

#define BAT_R1_OHM            1000000.0f
#define BAT_R2_OHM            1000000.0f

#define USB_R1_OHM            1000000.0f
#define USB_R2_OHM            1000000.0f

#define BAT_ADC_SAMPLES       32
#define BAT_ADC_DELAY_MS      5

#define BAT_MIN_VOLTAGE       3.20f
#define BAT_MAX_VOLTAGE       4.20f

#define USB_DETECT_THRESHOLD  4.0f

#define BAT_CALIBRATION_GAIN  1.0f
#define BAT_CALIBRATION_OFFSET 0.0f


// Reading page
// Temporisation
#define READING_DURATION_SECONDS 3600UL
#define CALENDAR_REFRESH_SECONDS 3600UL
#define WIFI_RETRY_SECONDS 300UL


#endif
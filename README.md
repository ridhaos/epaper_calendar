# Hejri Calendar

Hejri Calendar is a battery-powered desk calendar inspired by traditional tear-off paper calendars. It shows the Gregorian date in French alongside the Hijri date in Arabic. The header includes an estimated moon phase and turns red on Fridays.

The calendar synchronises its clock over NTP, gets local weather from OpenWeatherMap and requests the Hijri date and prayer times from AlAdhan. The bottom row shows Fajr, sunrise, Dhuhr, Asr, Maghrib and Isha.

After a successful refresh the controller sleeps for one hour. If the update fails, it retries after five minutes. The e-paper keeps the last image visible during sleep.

Press the wake button during calendar sleep to display a random Arabic verse, hadith, quotation or Wikipedia excerpt. Reading mode uses saved Wi-Fi credentials and falls back to a built-in verse if retrieval fails. The controller sleeps for 60 seconds with button wake disabled, then wakes to refresh the calendar.

## Hardware Design

The **Seeed Studio XIAO ESP32-C6** combines a compact RISC-V microcontroller, Wi-Fi, USB-C battery charging and deep sleep. A **4.2-inch tri-colour e-paper display (400 × 300 pixels)** recreates the black, white and red palette of a printed calendar without continuous refreshing.

### Components

| Quantity | Component | Notes |
| --- | --- | --- |
| 1 | Seeed Studio XIAO ESP32-C6 | Controller and charger |
| 1 | 4.2-inch GDEY042Z98 e-paper panel with compatible SPI driver board | Firmware uses GxEPD2_420c_GDEY042Z98 |
| 1 | 3.7 V, 1500 mAh rechargeable Li-ion battery | Single cell |
| 4 | 1 MΩ resistors | Two equal resistors per monitoring circuit |
| 1 | Normally open momentary pushbutton | Active-low reading input |
| 1 | USB-C data cable | Programming and charging |
| As needed | Wire, headers and mounting hardware | Match the display carrier and enclosure |
| Optional | Compatible external Wi-Fi antenna | Selected by default in the sketch |

### Pin mapping

The sketch uses the XIAO ESP32-C6 board's default SPI bus. D3 on the board is GPIO21. GPIO3 controls the antenna switch.

| XIAO pin | GPIO | Connection |
| --- | --- | --- |
| D0 / A0 | 0 | USB divider midpoint |
| D1 / A1 | 1 | Battery divider midpoint |
| D2 / A2 | 2 | Button to GND, internal pull-up |
| D3 | 21 | Display DC |
| D4 | 22 | Display RST / RES |
| D5 | 23 | Display BUSY |
| D6 | 16 | Display CS |
| D8 | 19 | Display CLK / SCK |
| D10 | 18 | Display DIN / MOSI |
| 3V3 | — | VCC for a 3.3 V-compatible display carrier |
| GND | — | Common return for display, button and dividers |

D9 (MISO) is unused. If moving the button, update both `READING_BUTTON_PIN` in `Config.h` and the GPIO wake mask in `ReadingPower.cpp`.

### Power and battery monitoring

Connect the battery to the XIAO battery pads, observing the marked polarity. USB-C supplies charging power. The two independent dividers halve their respective voltages before measurement.

```text
USB 5V ── 1 MΩ ──┬── 1 MΩ ── GND
                 └── D0

BAT+   ── 1 MΩ ──┬── 1 MΩ ── GND
                 └── D1
```

The firmware averages 32 samples per input and considers USB present at a reconstructed voltage of 4.0 V or higher. It estimates battery percentage from a voltage table. With USB absent, two valid readings at or below 3.3 V one second apart trigger a recharge warning showing percentage and voltage. The next check is one hour later. The percentage appears on the warning screen only.

### Assembly and first start

1. With power disconnected, wire the SPI carrier, button and dividers. Verify the carrier supply requirements and battery polarity against the [Seeed board guide](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/) and your display documentation.
2. Connect the external antenna or change `digitalWrite(14, HIGH)` to `digitalWrite(14, LOW)` in `setup()` for the onboard ceramic antenna. Keep GPIO3 low.
3. In Arduino IDE, install the Espressif ESP32 board package and select **XIAO_ESP32C6**. Install GxEPD2, Adafruit GFX, Adafruit BusIO, Dal with DalNoto fonts, ArduinoJson 7 and WiFiManager. The QR code uses the ESP32 core's ESP QR API.
4. Open `hejriCalendarProject.ino`. In `Config.h`, set your own `WEATHER_API_KEY` and setup access point credentials. Keep secrets out of published copies.
5. The defaults target Antibes, France. For another location, update the coordinates, prayer settings and `PRAYER_TIMEZONE`. Also adjust the POSIX time zone in `ApiManager::syncDateTime()` to match local daylight-saving rules.
6. Upload over USB-C. If saved Wi-Fi fails, scan the displayed QR code to join the setup network. Open the displayed address if the portal does not appear automatically. Select your home network and save its credentials.
7. Check the dates, weather and prayer times. Once the board sleeps, press and release the button and verify that the calendar returns after the reading interval. Compare battery readings with a meter before adjusting the calibration gain or offset.

The HTTPS clients currently use `setInsecure()`, so they skip server certificate verification.

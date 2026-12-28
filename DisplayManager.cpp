#include <qrcode.h>

#include <sys/_stdint.h>
#include <SPI.h>
#include <GxEPD2_3C.h>
#include <Dal.h>
#include <fonts/DalNoto22.h>
#include <fonts/DalNoto18.h>
#include <fonts/DalNoto14.h>

#include "GxEPD2.h"
#include "DisplayManager.h"
#include "ReadingManager.h"
#include "Config.h"
#include "bitmaps.h"

// Init Static Variable
int16_t DisplayManager::qrX = 0;
int16_t DisplayManager::qrY = 0;
uint8_t DisplayManager::qrScale = 3;

// Selected foreground colour
static uint16_t arabicForeground = GxEPD_BLACK;

/*
* Arabic Driver
*/
static DalText arabicHeader(&DalNoto22);
static DalText arabicMonth(&DalNoto18);
static DalText arabicPrayer(&DalNoto14);
/*
* Display Driver
*/

static GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display(
  GxEPD2_420c_GDEY042Z98(EPD_CS, EPD_DC, EPD_RES, EPD_BUSY)
);


/* 
* Text helper
* Classic built in GFX
*/
static void centeredText(const char* text, int16_t centerX, int16_t y, uint8_t size, uint16_t color)
{
  display.setFont(nullptr);
  display.setTextSize(size);
  display.setTextColor(color);

  int16_t x1, y1;
  uint16_t textWidth, textHeight;

  display.getTextBounds(text, 0, 0, &x1, &y1, &textWidth, &textHeight);

  display.setCursor(centerX - (textWidth/2), y);

  display.print(text);
}

// Translation Weather
static const char* meteoCourteFR(int conditionId)
{
    if (conditionId >= 200 && conditionId < 300)
        return "ORAGE";

    if (conditionId >= 300 && conditionId < 600)
        return "PLUIE";

    if (conditionId >= 600 && conditionId < 700)
        return "NEIGE";

    if (conditionId >= 700 && conditionId < 800)
        return "BRUME";

    switch (conditionId)
    {
        case 800: return "CIEL CLAIR";
        case 801:
        case 802: return "NUAGEUX";
        case 803:
        case 804: return "COUVERT";
        default:  return "VARIABLE";
    }
}

// Convert antialiased glyph pixels into
// clean pixels supported by our 3-colour panel.
static void arabicPixel(void* ctx, int x, int y, uint8_t alpha)
{
    // Threshold: discard weak antialiased pixels.
    // Draw only sufficiently solid glyph pixels.
    if (alpha >= 8)
    {
        display.drawPixel(
            x,
            y,
            arabicForeground
        );
    }
}

/*
* Text Helper for Arabic text.
*/
static void drawArabic(DalText& renderer, const char* text, int16_t x, int16_t y, int16_t boxWidth, DalAlign alignment, uint16_t foreground)
{
  arabicForeground = foreground;
  renderer.draw(text, x, y, boxWidth, alignment, arabicPixel, nullptr);
}


/*
* Weather Icon get
*/
const unsigned char* getWeatherBitmap(const String& icon)
{
  int iconId = (icon[0] - '0') * 10 + (icon[1] - '0');
  switch(iconId)
  {
    case 1:
      return (icon[2] == 'n') ? epd_bitmap_clear_sky_night : epd_bitmap_clear_sky;
    case 2:
      return epd_bitmap_few_clouds;
    case 3:
      return epd_bitmap_scattered_clouds;
    case 4:
      return epd_bitmap_broken_clouds;
    case 9:
      return epd_bitmap_shower_rain;
    case 10:
      return epd_bitmap_rain;
    case 11:
      return epd_bitmap_thunderstorm;
    case 13:
      return epd_bitmap_snow;
    case 50:
      return epd_bitmap_mist;
    
    default:
      return epd_bitmap_clear_sky;
  }
}

/*
* Moon Calculation
    // 0 = nouvelle lune
    // 0.25 = premier quartier
    // 0.50 = pleine lune
    // 0.75 = dernier quartier
*/

static float calculate(time_t utcTime){
  // Nouvelle lune de référence :
  // 6 janvier 2000, 18:14 UTC
  constexpr double reference = 947182440.0;

  constexpr double synodicDays = 29.530588853;
  constexpr double secondsPerDay = 86400.0;

  double elapsedDays =
      (static_cast<double>(utcTime) - reference)
      / secondsPerDay;

  double phase = fmod(
      elapsedDays / synodicDays, 1.0
  );

  if (phase < 0.0)
      phase += 1.0;

  return static_cast<float>(phase);
}

static float illumination(float phase)
{
        const float angle =
            phase * 2.0f * PI;

        return 0.5f * (1.0f - cosf(angle));
}


/*
* Initialization
*/
void DisplayManager::begin()
{
  DEBUG_PRINTLN("Initialize e-paper display....");

  SPI.begin();
  display.init(SERIAL_BAUDRATE);
  display.setRotation(DISPLAY_ROTATION);

  DEBUG_PRINTF("Display width: %d", display.width());
  DEBUG_PRINTF("Display height: %d", display.height());

  DEBUG_PRINTLN("E-Paper Init done.....");

}

/*
* Clear Display
*/
void DisplayManager::clear()
{
  display.setFullWindow();
  display.firstPage();
  do{
    display.fillScreen(GxEPD_WHITE);
  }while(display.nextPage());
}


/*
* Draw Moon
*/
void DisplayManager::drawMoonPhase(float phase)
{
    constexpr int16_t centerX = 200;
    constexpr int16_t centerY = 25;
    constexpr int16_t radius = 11;

    const float angle = 2.0f * PI * phase;
    const float terminator = cosf(angle);

    const bool waxing = phase < 0.5f;

    for (int16_t y = -radius; y <= radius; ++y)
    {
        float yn = float(y) / float(radius);
        float span = sqrtf(
            fmaxf(0.0f, 1.0f - yn * yn)
        );

        for (int16_t x = -radius; x <= radius; ++x)
        {
            float xn = float(x) / float(radius);

            if ((xn * xn + yn * yn) > 1.0f)
                continue;

            // Projection simplifiée du terminateur lunaire
            bool illuminated;

            if (waxing)
                illuminated = xn >= terminator * span;
            else
                illuminated = xn <= -terminator * span;

            display.drawPixel(
                centerX + x,
                centerY + y,
                illuminated
                    ? GxEPD_WHITE
                    : GxEPD_BLACK
            );
        }
    }

    // Fin contour noir
    display.drawCircle(
        centerX,
        centerY,
        radius,
        GxEPD_BLACK
    );
}

/*
* DASHBOARD Header
*/
void DisplayManager::drawHeader(const DateTimeData& date, const HijriData& hijri)
{
  const char* weekdayNames[] = {
    "DIMANCHE", "LUNDI", "MARDI",
    "MERCREDI", "JEUDI", "VENDREDI", "SAMEDI"
  };

  // Header background in Friday must be RED
  if(date.weekday == 5) {
    display.fillRoundRect(5, 5, 390, 40, 12, GxEPD_RED);
  }else{
    display.fillRoundRect(5, 5, 390, 40, 12, GxEPD_BLACK); 
  }


  // White seperator
  display.drawFastVLine(132, 11, 28, GxEPD_WHITE);
  display.drawFastVLine(268, 11, 28, GxEPD_WHITE);

  // fill header text

  if(date.weekday >= 0 && date.weekday <= 6){
    centeredText(weekdayNames[date.weekday], 68, 18, 2, GxEPD_WHITE);
  }else{
    centeredText("---", 68, 18, 2, GxEPD_WHITE);
  }

  // Display moon
  time_t nowUTC = time(nullptr);
  if(nowUTC > 1700000000){
    float phase = calculate(nowUTC);
    drawMoonPhase(phase);
  }

  if(hijri.valid){
    drawArabic(arabicHeader, hijri.weekdayArabic.c_str(), 270, 12, 122, DAL_CENTER, GxEPD_WHITE);
  }

}


void DisplayManager::drawDatePanels(const DateTimeData& date, const HijriData& hijri)
{

  const char* months[] = {
    "JANVIER", "FEVRIER", "MARS", "AVRIL",
    "MAI", "JUIN", "JUILLET", "AOUT",
    "SEPTEMBRE", "OCTOBRE", "NOVEMBRE", "DECEMBRE" 
  };

  const int16_t y = 51;
  const int16_t h = 96;

  // Gregorian panel
  display.drawRoundRect(8, y, 188, h, 12, GxEPD_RED);

  // Hijri panel
  display.drawRoundRect(204, y, 188, h, 12, GxEPD_RED);

  // Gregorian day
  char dayText[4];
  snprintf(dayText, sizeof(dayText), "%02d", date.day);
  centeredText(dayText, 102, 59, 5, GxEPD_RED);

  // Gregorian month
  const char* monthName = "UNKNOWN";
  if(date.month >= 1 && date.month <= 12){
    monthName = months[date.month -1];
  }
  centeredText(monthName, 102, 99, 2, GxEPD_BLACK);

  // Gregorian year band
  display.fillRoundRect(9, 119, 186, 27, 8, GxEPD_RED);

  char yearText[8];
  snprintf(yearText, sizeof(yearText), "%04d", date.year);
  centeredText(yearText, 102, 128, 2, GxEPD_WHITE);

    // Hijri day
  centeredText(hijri.day.c_str(), 298, 59, 5, GxEPD_RED);

  // centeredText("JUMADA II", 298, 100, 2, GxEPD_BLACK);
  drawArabic(arabicMonth, hijri.monthArabic.c_str(), 210, 94, 176, DAL_CENTER, GxEPD_BLACK);

  // Hijri year band
  display.fillRoundRect(205, 119, 186, 27, 8, GxEPD_RED);

  centeredText(hijri.year.c_str(), 298, 128, 2, GxEPD_WHITE);
}


/*
* Weather Panel
*/

void DisplayManager::drawWeatherPanel(const WeatherData& weather)
{
  display.drawRoundRect(8, 151, 384, 74, 10, GxEPD_BLACK);

  // Column separators
  display.drawFastVLine(91, 158, 60, GxEPD_BLACK);
  display.drawFastVLine(211, 158, 60, GxEPD_BLACK);
  display.drawFastVLine(305, 158, 60, GxEPD_BLACK);


  if(weather.valid){

    const unsigned char* icon = getWeatherBitmap(weather.iconCode);
    display.drawBitmap(16, 156, icon, 64, 64, GxEPD_BLACK);

    char temperatureText[16];
    snprintf(temperatureText, sizeof(temperatureText), "%.0f", weather.temperature);

    display.drawBitmap(178, 170, epd_bitmap_celcius_sign, 23, 13, GxEPD_RED);

    centeredText(temperatureText, 148, 180, 3, GxEPD_RED);

    char maxText[20];
    char minText[20];
    const char* description =
    meteoCourteFR(weather.id);

    snprintf(maxText, sizeof(maxText), "MAX %.0f C", weather.maxTemperature);
    snprintf(minText, sizeof(minText), "MIN %.0f C", weather.minTemperature);


    centeredText(maxText, 349, 160, 1, GxEPD_BLACK);
    centeredText(minText, 349, 180, 1, GxEPD_BLACK);
    centeredText(description, 349, 200, 1, GxEPD_BLACK);

    char humidityText[16];
    snprintf(humidityText, sizeof(humidityText), "%d%%", weather.humidity);

    centeredText(humidityText, 258, 180, 3, GxEPD_RED);
  }else{
    centeredText("NO WEATHER DATA", 200, 190, 1, GxEPD_BLACK);
  }


}


/*
* PRAYER Table
*/
void DisplayManager::drawPrayerTable(const PrayerData& prayer)
{
  const char* prayerNames[] = {
      "العشاء",
      "المغرب",
      "العصر",
      "الظهر",
      "الشروق",
      "الفجر"
  };

  String prayerTimes[] = {
    prayer.isha,
    prayer.maghrib,
    prayer.asr,
    prayer.dhuhr,
    prayer.sunrise,
    prayer.fajr
  };



  const int16_t startX = 105;
  const int16_t cellW = 47;

  display.drawRoundRect(8, 230, 384, 65, 9, GxEPD_BLACK);

  // Red title panel
  display.fillRoundRect(12, 234, 91, 57, 5, GxEPD_RED);

  centeredText("Antibes", 57, 250, 2, GxEPD_WHITE);

  centeredText("France", 57, 277, 1, GxEPD_WHITE);


  for (int i = 0; i < 6; i++)
  {
      int16_t centerX = startX + i * cellW + cellW  / 2;
      drawArabic(arabicPrayer, prayerNames[i], centerX - 23, 240, 46, DAL_CENTER, GxEPD_BLACK);
      display.fillRoundRect(centerX -21, 261, 42, 25, 5, GxEPD_RED);

      if(prayer.valid && prayerTimes[i].length() > 0){
        int spacePosition = prayerTimes[i].indexOf(' ');

        if(spacePosition >= 0){
          prayerTimes[i].remove(spacePosition);
        }

        centeredText(prayerTimes[i].c_str(), centerX, 270, 1, GxEPD_WHITE);
      }else{
        centeredText("--:--", centerX, 270, 1, GxEPD_WHITE);
      }
  }
}

/*
* DASHBOARD Draw
*/
void DisplayManager::drawCalender(const WeatherData& weather, const DateTimeData& date, const PrayerData& prayer, const HijriData& hijri)
{
  DEBUG_PRINTLN("Drawing dashboard....");

  display.setFullWindow();
  display.firstPage();
  
  do{

      display.fillScreen(GxEPD_WHITE);

      drawHeader(date, hijri);
      drawDatePanels(date, hijri);
      drawWeatherPanel(weather);
      drawPrayerTable(prayer);

  }while(display.nextPage());
  DEBUG_PRINTLN("Drawing dashboard Complete!!");
}

/*
* Hibernation (go to sleep)
*/
void DisplayManager::sleep()
{
  DEBUG_PRINTLN("Putting display to sleep......");
  display.hibernate();
}

/*
* Get Dimensions
*/
uint16_t DisplayManager::width()
{
  return display.width();
}

uint16_t DisplayManager::height()
{
  return display.height();
}

// Draw Icon it depends
void DisplayManager::drawWeatherIcon()
{
  for(int i =0; i<10; i++){
    display.firstPage();
    do{
      switch(i){
          case 0:
            display.drawBitmap(16, 156, epd_bitmap_clear_sky_night, 64, 64, GxEPD_BLACK);
            break;
          case 1:
            display.drawBitmap(16, 156, epd_bitmap_clear_sky, 64, 64, GxEPD_BLACK);
            break;
          case 2:
            display.drawBitmap(16, 156, epd_bitmap_few_clouds, 64, 64, GxEPD_BLACK);
            break;
          case 3:
            display.drawBitmap(16, 156, epd_bitmap_scattered_clouds, 64, 64, GxEPD_BLACK);
            break;
          case 4:
            display.drawBitmap(16, 156, epd_bitmap_broken_clouds, 64, 64, GxEPD_BLACK);
            break;
          case 5:
            display.drawBitmap(16, 156, epd_bitmap_shower_rain, 64, 64, GxEPD_BLACK);
            break;
          case 6:
            display.drawBitmap(16, 156, epd_bitmap_rain, 64, 64, GxEPD_BLACK);
            break;
          case 7:
            display.drawBitmap(16, 156, epd_bitmap_thunderstorm, 64, 64, GxEPD_BLACK);
            break;
          case 8:
            display.drawBitmap(16, 156, epd_bitmap_snow, 64, 64, GxEPD_BLACK);
            break;
          case 9:
            display.drawBitmap(16, 156, epd_bitmap_mist, 64, 64, GxEPD_BLACK);
            break;    
        }
      }while(display.nextPage());
      delay(3000);
  }
}

void DisplayManager::qrCodeCallback(
    esp_qrcode_handle_t qrcode)
{
    int size = esp_qrcode_get_size(qrcode);

    const int quietZone = 4;

    int totalSize =
        (size + 2 * quietZone) * qrScale;

    display.fillRect(
        qrX,
        qrY,
        totalSize,
        totalSize,
        GxEPD_WHITE
    );

    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            if (esp_qrcode_get_module(qrcode, x, y))
            {
                display.fillRect(
                    qrX + (x + quietZone) * qrScale,
                    qrY + (y + quietZone) * qrScale,
                    qrScale,
                    qrScale,
                    GxEPD_BLACK
                );
            }
        }
    }
}

void DisplayManager::drawQRCode(const String& content, int16_t x, int16_t y, uint8_t scale)
{
    qrX = x;
    qrY = y;
    qrScale = scale;

    esp_qrcode_config_t config =
        ESP_QRCODE_CONFIG_DEFAULT();

    config.display_func = qrCodeCallback;
    config.max_qrcode_version = 4;
    config.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;

    esp_err_t result = esp_qrcode_generate(
        &config,
        content.c_str()
    );

    if (result != ESP_OK)
    {
        Serial.printf(
            "QR generation failed: %d\n",
            result
        );
    }
}

void DisplayManager::drawWiFiConfigScreen(const String& wifiQRCode, const String& ssid, const String& ip)
{
    display.setFullWindow();

    display.firstPage();

    do
    {
        display.fillScreen(GxEPD_WHITE);

        /*
         * Header
         */

        display.fillRoundRect(
            5, 5, 390, 40,
            10, GxEPD_RED
        );

        centeredText("CONFIGURATION WIFI", 200, 17, 2, GxEPD_WHITE);
        /*
         * Instructions
         */

        centeredText("Connexion WIFI introuvable", 200, 59, 1, GxEPD_BLACK);
        centeredText("Scanner le QR code avec votre smartphone", 200, 77, 1, GxEPD_BLACK);
        /*
         * QR code
         * Maximum version 4:
         * (33 + 8) * 4 = 164 pixels
         */

        drawQRCode(
            wifiQRCode,
            118,
            88,
            4
        );


        /*
         * Access point name
         */

        display.setTextColor(GxEPD_BLACK);
        display.setTextSize(1);

        int16_t ssidX =
            (400 - ssid.length() * 6) / 2;

        display.setCursor(ssidX, 253);
        display.print(ssid);


        /*
         * Manual configuration URL
         */

        display.drawRoundRect(
            8, 268, 384, 25,
            6, GxEPD_RED
        );

        String url = "http://" + ip;

        int16_t urlX =
            (400 - url.length() * 6) / 2;

        display.setTextColor(GxEPD_RED);
        display.setCursor(urlX, 277);
        display.print(url);

    } while (display.nextPage());

    display.hibernate();
}

void DisplayManager::drawLowBatteryScreen(float voltage, uint8_t percentage)
{
    display.setFullWindow();

    display.firstPage();

    do
    {
        display.fillScreen(GxEPD_WHITE);

        // En-tête rouge
        display.fillRoundRect(
            5, 5, 390, 48,
            10, GxEPD_RED
        );

        display.setFont(nullptr);
        display.setTextColor(GxEPD_WHITE);
        display.setTextSize(2);

        display.setCursor(94, 21);
        display.print("BATTERIE FAIBLE");

        // Grand symbole de batterie
        display.drawRoundRect(
            112, 80, 175, 77,
            8, GxEPD_BLACK
        );

        display.fillRect(
            287, 102, 9, 33,
            GxEPD_BLACK
        );

        // Niveau faible en rouge
        display.fillRect(
            121, 89, 22, 59,
            GxEPD_RED
        );

        // Message principal
        display.setTextColor(GxEPD_RED);
        display.setTextSize(2);

        display.setCursor(41, 195);
        display.print("RECHARGEZ L'APPAREIL");

        // Informations de diagnostic
        display.setTextColor(GxEPD_BLACK);
        display.setTextSize(1);

        display.setCursor(140, 230);
        display.print("Niveau : ");
        display.print(percentage);
        display.print("%");

        display.setCursor(140, 247);
        display.print("Tension : ");
        display.print(voltage, 2);
        display.print(" V");

        display.drawRoundRect(
            8, 268, 384, 25,
            6, GxEPD_RED
        );

        display.setCursor(85, 284);
        display.print("Branchez le chargeur USB");

    } while (display.nextPage());

    display.hibernate();
}


static DalText readingText(&DalNoto22);

// Callback de rendu Dal vers GxEPD2
static void readingPixel(
    void* ctx,
    int x,
    int y,
    uint8_t alpha)
{
    (void)ctx;

    if (x < 0 || x >= 400 ||
        y < 0 || y >= 300)
        return;

    if (alpha >= 8)
    {
        display.drawPixel(
            x, y, GxEPD_BLACK
        );
    }
}

// Ajuster un texte à la hauteur disponible.
// Coupe uniquement à la fin d'un mot.
static String fitReadingText(
    const String& original,
    uint16_t width,
    uint16_t maxHeight)
{
    String text = original;

    text.replace("\r", " ");
    text.replace("\n", " ");
    text.trim();

    readingText.setLineGap(3);

    for (int attempt = 0;
         attempt < 150 && !text.isEmpty();
         ++attempt)
    {
        size_t codepoints = 0;

        for (size_t i = 0; i < text.length(); ++i)
        {
            if (((uint8_t)text[i] & 0xC0) != 0x80)
                ++codepoints;
        }

        if (codepoints <= 220 &&
            readingText.measure(
                text.c_str(), width
            ) <= maxHeight)
        {
            return text;
        }

        int lastSpace = text.lastIndexOf(' ');

        if (lastSpace <= 0)
            return "";

        text.remove(lastSpace);
        text.trim();
    }

    return "";
}

void DisplayManager::drawReadingScreen(
    const ReadingContent& content)
{
    String body = fitReadingText(
        content.text, 360, 170
    );

    String source = fitReadingText(
        content.source, 350, 34
    );

    if (body.isEmpty())
        body = "تعذر عرض النص";

    if (source.isEmpty())
        source = "المصدر غير متاح";

    display.setFullWindow();
    display.firstPage();

    do
    {
        display.fillScreen(GxEPD_WHITE);

        // Titre rouge
        display.fillRoundRect(
            5, 5, 390, 40,
            10, GxEPD_RED
        );

        display.setFont(nullptr);
        display.setTextColor(GxEPD_WHITE);
        display.setTextSize(2);

        display.setCursor(94, 18);
        display.print("LECTURE DU JOUR");

        // Zone de lecture
        display.drawRoundRect(
            8, 52, 384, 187,
            8, GxEPD_BLACK
        );

        // Texte arabe
        readingText.draw(
            body.c_str(),
            20, 64,
            360,
            DAL_RIGHT,
            readingPixel,
            nullptr
        );

        // Référence
        display.drawRoundRect(
            8, 246, 384, 45,
            6, GxEPD_RED
        );

        readingText.draw(
            source.c_str(),
            21, 253,
            350,
            DAL_RIGHT,
            readingPixel,
            nullptr
        );

    } while (display.nextPage());

    display.hibernate();
}


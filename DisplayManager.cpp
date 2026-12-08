#include <sys/_stdint.h>
#include "GxEPD2.h"
#include "DisplayManager.h"
#include "Config.h"
#include <SPI.h>
#include <GxEPD2_3C.h>
#include <Dal.h>
#include <fonts/DalNoto22.h>
#include <fonts/DalNoto18.h>
#include <fonts/DalNoto14.h>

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
* Initialization
*/
void DisplayManager::begin()
{
  Serial.println("Initialize e-paper display....");

  SPI.begin();
  display.init(SERIAL_BAUDRATE);
  display.setRotation(DISPLAY_ROTATION);

  Serial.printf("Display width: %d", display.width());
  Serial.printf("Display height: %d", display.height());

  Serial.println("E-Paper Init done.....");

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
* DASHBOARD Header
*/
void DisplayManager::drawHeader()
{
  // Header background
  display.fillRoundRect(5, 5, 390, 40, 12, GxEPD_RED);

  // White seperator
  display.drawLine(132, 11, 132, 39, GxEPD_WHITE);
  display.drawLine(268, 11, 268, 39, GxEPD_WHITE);

  // fill header text
  centeredText("VENDREDI", 68, 17, 2, GxEPD_WHITE); // Day in French

  centeredText("15:00", 200, 13, 3, GxEPD_WHITE); // Time

  // centeredText("الجمعة", 331, 17, 2, GxEPD_WHITE); // Day in Arabic
  drawArabic(arabicHeader, "الجمعة", 270, 12, 122, DAL_CENTER, GxEPD_WHITE);
}


void DisplayManager::drawDatePanels()
{
  const int16_t y = 51;
  const int16_t h = 96;

  // Gregorian panel
  display.drawRoundRect(8, y, 188, h, 12, GxEPD_RED);

  // Hijri panel
  display.drawRoundRect(204, y, 188, h, 12, GxEPD_RED);

  // Gregorian day
  centeredText("08", 102, 54, 5, GxEPD_RED);

  centeredText("DECEMBER", 102, 100, 2, GxEPD_BLACK);

  // Gregorian year band
  display.fillRoundRect(9, 119, 186, 27, 8, GxEPD_RED);

  centeredText("2026", 102, 123, 2, GxEPD_WHITE);

    // Hijri day
  centeredText("28", 298, 54, 5, GxEPD_RED);

  // centeredText("JUMADA II", 298, 100, 2, GxEPD_BLACK);
  drawArabic(arabicMonth, "جمادى الآخرة", 210, 94, 176, DAL_CENTER, GxEPD_BLACK);

  // Hijri year band
  display.fillRoundRect(205, 119, 186, 27, 8, GxEPD_RED);

  centeredText("1448", 298, 123, 2, GxEPD_WHITE);
}


/*
* Weather Panel
*/

void DisplayManager::drawWeatherPanel()
{
  display.drawRoundRect(8, 151, 384, 74, 10, GxEPD_BLACK);

  // Column separators
  display.drawLine(91, 158, 91, 218, GxEPD_BLACK);
  display.drawLine(211, 158, 211, 218, GxEPD_BLACK);
  display.drawLine(305, 158, 305, 218, GxEPD_BLACK);

  // Simple sun icon
  display.fillCircle(39, 183, 12, GxEPD_RED);

  display.drawLine(39, 163, 39, 157, GxEPD_RED);
  display.drawLine(39, 203, 39, 209, GxEPD_RED);
  display.drawLine(19, 183, 13, 183, GxEPD_RED);
  display.drawLine(59, 183, 65, 183, GxEPD_RED);

  // Cloud outline
  display.drawCircle(57, 193, 11, GxEPD_BLACK);
  display.drawCircle(72, 196, 9, GxEPD_BLACK);
  display.drawLine(47, 204, 79, 204, GxEPD_BLACK);

  // Temperature and condition
  centeredText("18 C", 151, 162, 3, GxEPD_RED);

  centeredText("PARTLY CLOUDY", 151, 196, 1, GxEPD_BLACK);

  // Min / Max / Wind
  display.setTextSize(1);
  display.setTextColor(GxEPD_BLACK);

  display.setCursor(218, 164);
  display.print("MAX 19 C");

  display.setCursor(218, 184);
  display.print("MIN 12 C");

  display.setCursor(218, 204);
  display.print("WIND 8 KM/H");

  // Location
  centeredText("ANTIBES", 349, 166, 2, GxEPD_BLACK);

  centeredText("FRANCE", 349, 192, 1, GxEPD_BLACK);
}


/*
* PRAYER Table
*/
void DisplayManager::drawPrayerTable()
{
  display.drawRoundRect(8, 230, 384, 65, 9, GxEPD_BLACK);

  // Red title panel
  display.fillRoundRect(12, 234, 91, 57, 5, GxEPD_RED);

  centeredText("PRAYER", 57, 245, 2, GxEPD_WHITE);

  centeredText("TIMES", 57, 268, 1, GxEPD_WHITE);

  const char* names[] = {
      "الفجر",
      "الشروق.",
      "الظهر",
      "العصر",
      "المغرب",
      "العشاء"
  };

  const char* times[] = {
      "06:18",
      "07:52",
      "12:35",
      "15:15",
      "17:19",
      "18:43"
  };

  const int16_t startX = 105;
  const int16_t cellW = 47;

  for (int i = 0; i < 6; i++)
  {
      int16_t centerX = startX + i * cellW + cellW  / 2;

      // Vertical separator
      if (i > 0)
      {
          display.drawLine(startX + (i * cellW), 238, startX + (i * cellW), 286, GxEPD_BLACK);
      }

      drawArabic(arabicPrayer, names[i], centerX - 23, 240, 46, DAL_CENTER, GxEPD_BLACK);

      // Red time background
      display.fillRoundRect(centerX - 21, 261, 42, 25, 5, GxEPD_RED);

      centeredText(times[i], centerX, 268, 1, GxEPD_WHITE);
  }
}

/*
* DASHBOARD Draw
*/
void DisplayManager::drawCalender()
{
  Serial.println("Drawing dashboard....");

  display.setFullWindow();
  display.firstPage();
  
  do{

      display.fillScreen(GxEPD_WHITE);

      drawHeader();
      drawDatePanels();
      drawWeatherPanel();
      drawPrayerTable();

  }while(display.nextPage());
  Serial.println("Drawing dashboard Complete!!");
}

/*
* Hibernation (go to sleep)
*/
void DisplayManager::sleep()
{
  Serial.println("Putting display to sleep......");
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





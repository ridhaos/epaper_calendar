#ifndef _DISPLAY_MANAGER_H_
#define _DISPLAY_MANAGER_H_

#include <Arduino.h>

class DisplayManager {
  public:
    
    // Init Hardware and Display
    void begin();

    // Clear display to white
    void clear();

    // Draw Calendar
    void drawCalender();

    // Put Display into sleep mode
    void sleep();

    // Get Display dimensions
    uint16_t width();
    uint16_t height();

  private:
    void drawHeader();
    void drawDatePanels();
    void drawWeatherPanel();
    void drawPrayerTable();
};

#endif
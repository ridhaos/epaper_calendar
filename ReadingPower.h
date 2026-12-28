#ifndef _READING_POWER_H_
#define _READING_POWER_H_

#include <Arduino.h>
#include <esp_sleep.h>
#include "Config.h"

namespace ReadingPower
{
    enum class Action : uint8_t
    {
        CALENDAR,
        READING
    };

    void begin();
    Action getNextAction();

    void sleepCalendar(uint32_t seconds);
    void sleepReading();
}

#endif // _READING_POWER_H_
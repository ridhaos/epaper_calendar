
#include "ReadingPower.h"

namespace
{
    constexpr uint32_t MAGIC = 0xCA1E2026;

    RTC_DATA_ATTR uint32_t stateMagic = 0;
    RTC_DATA_ATTR bool readingActive = false;

    void enterSleep(
        uint32_t seconds,
        bool readingMode)
    {
        readingActive = readingMode;
        stateMagic = MAGIC;

        esp_sleep_disable_wakeup_source(
            ESP_SLEEP_WAKEUP_ALL
        );

        ESP_ERROR_CHECK(
            esp_sleep_enable_timer_wakeup(
                (uint64_t)seconds * 1000000ULL
            )
        );

        // En mode calendrier, bouton autorisé.
        // En mode lecture, uniquement le timer.
        if (!readingMode)
        {
            uint32_t start = millis();

            // Attendre que le bouton soit relâché.
            while (digitalRead(READING_BUTTON_PIN) == LOW &&
                   millis() - start < 10000UL)
            {
                delay(20);
            }

            delay(80);

            if (digitalRead(READING_BUTTON_PIN) == HIGH)
            {
                ESP_ERROR_CHECK(
                    esp_sleep_enable_ext1_wakeup(
                        1ULL << GPIO_NUM_2,
                        ESP_EXT1_WAKEUP_ANY_LOW
                    )
                );
            }
        }

        Serial.printf(
            "Deep sleep : %lu secondes\n",
            (unsigned long)seconds
        );

        Serial.flush();

        esp_deep_sleep_start();
    }
}

namespace ReadingPower
{
    void begin()
    {
        pinMode(READING_BUTTON_PIN, INPUT_PULLUP);
    }

    Action getNextAction()
    {
        esp_sleep_wakeup_cause_t cause =
            esp_sleep_get_wakeup_cause();

        if (stateMagic != MAGIC ||
            cause == ESP_SLEEP_WAKEUP_UNDEFINED)
        {
            stateMagic = MAGIC;
            readingActive = false;
            return Action::CALENDAR;
        }

        // Lecture terminée : restaurer le calendrier.
        if (readingActive)
        {
            readingActive = false;
            return Action::CALENDAR;
        }

        if (cause == ESP_SLEEP_WAKEUP_EXT1)
        {
            return Action::READING;
        }

        return Action::CALENDAR;
    }

    void sleepCalendar(uint32_t seconds)
    {
        enterSleep(seconds, false);
    }

    void sleepReading()
    {
        enterSleep(
            READING_DURATION_SECONDS,
            true
        );
    }
}

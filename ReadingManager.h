#ifndef _READING_MANAGER_H_
#define _READING_MANAGER_H_

#include <Arduino.h>

struct ReadingContent
{
    String text;
    String source;
    String category;
    bool valid = false;
};

class ReadingManager
{
public:
    bool fetchRandom(ReadingContent& content);

private:
    bool fetchQuote(
        const char* category,
        ReadingContent& content
    );

    bool fetchWikipedia(
        ReadingContent& content
    );

    bool httpsGet(
        const String& url,
        String& result,
        size_t maxBytes
    );

    static String extractDiv(
        const String& html,
        const char* className
    );

    static String cleanHtml(String value);
};

#endif //_READING_MANAGER_H_

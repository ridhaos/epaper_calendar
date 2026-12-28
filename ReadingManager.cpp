
#include "ReadingManager.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

bool ReadingManager::httpsGet(
    const String& url,
    String& result,
    size_t maxBytes)
{
    WiFiClientSecure client;

    // Prototype uniquement.
    // Utiliser une autorité de certification
    // pour la version définitive.
    client.setInsecure();

    HTTPClient http;
    http.setTimeout(8000);
    http.setFollowRedirects(
        HTTPC_STRICT_FOLLOW_REDIRECTS
    );

    if (!http.begin(client, url))
        return false;

    int status = http.GET();

    if (status != HTTP_CODE_OK)
    {
        Serial.printf("Erreur HTTP : %d\n", status);
        http.end();
        return false;
    }

    int length = http.getSize();

    if (length > 0 &&
        (size_t)length > maxBytes)
    {
        http.end();
        return false;
    }

    result = "";
    result.reserve(maxBytes);

    WiFiClient* stream = http.getStreamPtr();

    unsigned long lastData = millis();
    uint8_t buffer[256];

    while (http.connected())
    {
        int available = stream->available();

        if (available <= 0)
        {
            if (length >= 0 &&
                result.length() >= (size_t)length)
                break;

            if (millis() - lastData > 8000)
                break;

            delay(5);
            continue;
        }

        size_t remaining =
            maxBytes - result.length();

        if (remaining == 0)
        {
            result = "";
            break;
        }

        size_t count = min(
            (size_t)available,
            min(sizeof(buffer), remaining)
        );

        int received = stream->readBytes(
            buffer, count
        );

        if (received <= 0)
            break;

        for (int i = 0; i < received; ++i)
            result += (char)buffer[i];

        lastData = millis();

        if (length >= 0 &&
            result.length() >= (size_t)length)
            break;
    }

    bool success =
        !result.isEmpty() &&
        (length < 0 ||
         result.length() == (size_t)length);

    http.end();
    return success;
}

String ReadingManager::cleanHtml(String value)
{
    value.replace("<br>", " ");
    value.replace("<br/>", " ");
    value.replace("<br />", " ");

    String result;
    result.reserve(value.length());

    bool inTag = false;

    for (size_t i = 0; i < value.length(); ++i)
    {
        char c = value[i];

        if (c == '<')
        {
            inTag = true;
            continue;
        }

        if (c == '>')
        {
            inTag = false;
            continue;
        }

        if (!inTag)
            result += c;
    }

    result.replace("&nbsp;", " ");
    result.replace("&quot;", "\"");
    result.replace("&#39;", "'");
    result.replace("&apos;", "'");
    result.replace("&lt;", "<");
    result.replace("&gt;", ">");
    result.replace("&amp;", "&");

    // Décodage des entités numériques HTML,
    // notamment les caractères arabes.
    int pos = 0;

    while ((pos = result.indexOf("&#", pos)) >= 0)
    {
        int end = result.indexOf(';', pos + 2);

        if (end < 0 || end - pos > 12)
        {
            pos += 2;
            continue;
        }

        String number = result.substring(
            pos + 2, end
        );

        int base = 10;

        if (number.startsWith("x") ||
            number.startsWith("X"))
        {
            number.remove(0, 1);
            base = 16;
        }

        char* tail = nullptr;

        unsigned long cp = strtoul(
            number.c_str(), &tail, base
        );

        if (!tail || *tail ||
            cp == 0 || cp > 0x10FFFF ||
            (cp >= 0xD800 && cp <= 0xDFFF))
        {
            pos += 2;
            continue;
        }

        String utf8;

        if (cp <= 0x7F)
        {
            utf8 += char(cp);
        }
        else if (cp <= 0x7FF)
        {
            utf8 += char(0xC0 | (cp >> 6));
            utf8 += char(0x80 | (cp & 0x3F));
        }
        else if (cp <= 0xFFFF)
        {
            utf8 += char(0xE0 | (cp >> 12));
            utf8 += char(0x80 | ((cp >> 6) & 0x3F));
            utf8 += char(0x80 | (cp & 0x3F));
        }
        else
        {
            utf8 += char(0xF0 | (cp >> 18));
            utf8 += char(0x80 | ((cp >> 12) & 0x3F));
            utf8 += char(0x80 | ((cp >> 6) & 0x3F));
            utf8 += char(0x80 | (cp & 0x3F));
        }

        result =
            result.substring(0, pos) +
            utf8 +
            result.substring(end + 1);

        pos += utf8.length();
    }

    result.replace("\r", " ");
    result.replace("\n", " ");
    result.replace("\t", " ");

    while (result.indexOf("  ") >= 0)
        result.replace("  ", " ");

    result.trim();
    return result;
}

String ReadingManager::extractDiv(
    const String& html,
    const char* className)
{
    int pos = 0;

    while ((pos = html.indexOf("<div", pos)) >= 0)
    {
        int tagEnd = html.indexOf('>', pos);

        if (tagEnd < 0)
            return "";

        String tag = html.substring(
            pos, tagEnd + 1
        );

        if (tag.indexOf("class=") >= 0 &&
            tag.indexOf(className) >= 0)
        {
            int end = html.indexOf(
                "</div>", tagEnd + 1
            );

            if (end < 0)
                return "";

            String content = html.substring(
                tagEnd + 1, end
            );

            return cleanHtml(content);
        }

        pos = tagEnd + 1;
    }

    return "";
}

bool ReadingManager::fetchQuote(
    const char* category,
    ReadingContent& content)
{
    String response;

    String url =
        "https://quotes.assayyaad.pro/api"
        "?lang=ar&cat=" + String(category);

    if (!httpsGet(url, response, 16384))
        return false;

    String quote = extractDiv(
        response, "quote"
    );

    String source = extractDiv(
        response, "src"
    );

    if (quote.length() < 12 ||
        quote.length() > 900)
        return false;

    content.text = quote;

    content.source = source.length()
        ? source : "المصدر غير متاح";

    if (!strcmp(category, "verses"))
        content.category = "آية قرآنية";
    else if (!strcmp(category, "hadith"))
        content.category = "حديث نبوي";
    else
        content.category = "اقتباس";

    content.valid = true;

    return true;
}

bool ReadingManager::fetchWikipedia(
    ReadingContent& content)
{
    const String url =
        "https://ar.wikipedia.org/w/api.php"
        "?action=query"
        "&generator=random"
        "&grnnamespace=0"
        "&grnlimit=1"
        "&prop=extracts"
        "&exintro=1"
        "&explaintext=1"
        "&format=json"
        "&formatversion=2";

    String response;

    if (!httpsGet(url, response, 24576))
        return false;

    JsonDocument doc;

    if (deserializeJson(doc, response))
        return false;

    JsonArray pages =
        doc["query"]["pages"].as<JsonArray>();

    if (pages.isNull() || pages.size() == 0)
        return false;

    String title =
        pages[0]["title"].as<String>();

    String extract =
        pages[0]["extract"].as<String>();

    extract.replace("\n", " ");
    extract.trim();

    if (extract.length() < 45 ||
        extract.length() > 2000)
        return false;

    content.text = extract;
    content.source =
        "ويكيبيديا العربية: " + title;

    content.category = "معلومة ثقافية";
    content.valid = true;

    return true;
}

bool ReadingManager::fetchRandom(
    ReadingContent& content)
{
    content = ReadingContent{};

    if (WiFi.status() != WL_CONNECTED)
        return false;

    int first = random(0, 4);

    // Si une API échoue, essayer les autres.
    for (int i = 0; i < 4; ++i)
    {
        int selected = (first + i) % 4;

        bool success = false;

        switch (selected)
        {
            case 0:
                success = fetchQuote(
                    "verses", content
                );
                break;

            case 1:
                success = fetchQuote(
                    "hadith", content
                );
                break;

            case 2:
                success = fetchQuote(
                    "quotes", content
                );
                break;

            case 3:
                success = fetchWikipedia(content);
                break;
        }

        if (success)
        {
            Serial.printf(
                "Categorie : %s\n",
                content.category.c_str()
            );

            return true;
        }
    }

    return false;
}

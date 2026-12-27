
#include "WifiManagerCalendar.h"
#include "Config.h"

/*
 * Connect to saved Wi-Fi credentials.
 * Start configuration portal if connection fails.
 */

bool WifiManagerCalendar::connectWiFi(DisplayManager& display)
{
    WiFi.mode(WIFI_STA);

    wm.setConnectTimeout(
        WIFI_CONNECT_TIMEOUT_S
    );

    wm.setConfigPortalTimeout(
        WIFI_PORTAL_TIMEOUT_S
    );

    wm.setConfigPortalBlocking(true);

    wm.setAPCallback(
        [this, &display](WiFiManager* manager)
        {
            configModeCallback(manager, display);
        }
    );

    Serial.println("Connecting to WiFi...");

    bool connected = wm.autoConnect(
        AP_SSID,
        AP_PASSWORD
    );

    if (!connected)
    {
        Serial.println(
            "WiFi connection failed or portal timed out"
        );

        return false;
    }

    Serial.println("WiFi connected successfully");

    Serial.print("SSID: ");
    Serial.println(WiFi.SSID());

    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    return true;
}


/*
 * Generate Wi-Fi QR code payload
 */

String WifiManagerCalendar::generateWiFiQRCode(const String& ssid)
{
    return String("WIFI:T:WPA;S:") +
           ssid +
           ";P:" +
           AP_PASSWORD +
           ";;";
}


/*
 * Called when WiFiManager enters configuration mode
 */

void WifiManagerCalendar::configModeCallback(WiFiManager* manager, DisplayManager& display)
{
    Serial.println("Entering configuration mode");

    String ssid = manager->getConfigPortalSSID();

    String ip = WiFi.softAPIP().toString();

    String qrContent = generateWiFiQRCode(ssid);

    Serial.print("AP SSID: ");
    Serial.println(ssid);

    Serial.print("AP IP: ");
    Serial.println(ip);

    display.drawWiFiConfigScreen(
        qrContent,
        ssid,
        ip
    );
}


/*
 * Check connection status
 */

bool WifiManagerCalendar::isConnected() const
{
    return WiFi.status() == WL_CONNECTED;
}


/*
 * Disconnect and disable Wi-Fi
 * without erasing saved credentials
 */

void WifiManagerCalendar::disconnect()
{
    WiFi.disconnect();

    WiFi.mode(WIFI_OFF);

    Serial.println("WiFi disabled");
}


/*
 * Erase stored Wi-Fi configuration
 */

void WifiManagerCalendar::resetSettings()
{
    wm.resetSettings();

    Serial.println("WiFi credentials erased");
}


#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

#include "config.h"
#include "common.h"

static uint32_t lastWiFiAttempt = 0;
static uint32_t lastNtpAttempt = 0;

bool clockIsValid()
{
    return time(nullptr) > 1767225600;
}

void networkBegin()
{
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    lastWiFiAttempt = millis();

    Serial.printf(
        "Conectando ao Wi-Fi: %s\n",
        WIFI_SSID);
}

void networkUpdate()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        if (
            millis() - lastWiFiAttempt >=
            WIFI_RETRY_INTERVAL_MS)
        {
            lastWiFiAttempt = millis();

            Serial.println("Reconectando ao Wi-Fi...");

            WiFi.disconnect();
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        }

        return;
    }

    if (!clockIsValid())
    {
        if (millis() - lastNtpAttempt >= 60000)
        {
            lastNtpAttempt = millis();

            configTzTime(
                TIMEZONE,
                NTP_SERVER_1,
                NTP_SERVER_2);

            Serial.println("Solicitando sincronizacao NTP.");
        }
    }
}

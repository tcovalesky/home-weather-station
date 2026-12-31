
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <atomic>
#include <esp_sntp.h>

#include "config.h"
#include "common.h"
#include "clock_policy.h"

static uint32_t lastWiFiAttempt = 0;
static clock_policy::SyncRequester syncRequester(NTP_RETRY_INTERVAL_MS);

// Set from the network task when the internet time arrives.
static std::atomic<bool> clockConfirmed(false);

static void onTimeSync(struct timeval *)
{
    clockConfirmed = true;
}

bool clockIsValid()
{
    return time(nullptr) > 1767225600;
}

bool clockIsConfirmed()
{
    return clockConfirmed;
}

void networkBegin()
{
    sntp_set_time_sync_notification_cb(onTimeSync);
    sntp_set_sync_interval(NTP_SYNC_INTERVAL_MS);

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
    const bool connected = WiFi.status() == WL_CONNECTED;

    if (syncRequester.shouldRequest(millis(), connected, clockIsConfirmed()))
    {
        configTzTime(
            TIMEZONE,
            NTP_SERVER_1,
            NTP_SERVER_2);

        Serial.println("Solicitando sincronizacao NTP.");
    }

    if (
        !connected &&
        millis() - lastWiFiAttempt >= WIFI_RETRY_INTERVAL_MS)
    {
        lastWiFiAttempt = millis();

        Serial.println("Reconectando ao Wi-Fi...");

        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
}

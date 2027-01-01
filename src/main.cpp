#include <Arduino.h>
#include <math.h>
#include <WiFi.h>

#include "config.h"
#include "common.h"
#include "clock_policy.h"

bool sensorReady = false;
bool fsReady = false;

float pressureHpa = 0.0f;
float temperatureC = 0.0f;

String trendText = "Estavel";
float trendRate = 0.0f;

uint32_t lastSample = 0;

static clock_policy::RecordSchedule recordSchedule(
    LOG_INTERVAL_MS,
    CLOCK_GRACE_MS);

void setup()
{
    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("ESP32-S3 BAROMETER");

    storageBegin();
    sensorBegin();
    networkBegin();

    const uint32_t start = millis();

    while (
        WiFi.status() != WL_CONNECTED &&
        millis() - start < 15000)
    {
        delay(250);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.print("Wi-Fi conectado. IP: ");
        Serial.println(WiFi.localIP());
    }
    else
    {
        Serial.println("Wi-Fi ainda nao conectado.");
    }

    webserverBegin();

    lastSample = millis();

    sensorUpdate();
}

void measurementUpdate()
{
    const uint32_t now = millis();

    if (now - lastSample >= SAMPLE_INTERVAL_MS)
    {
        lastSample = now;
        sensorUpdate();
    }

    if (recordSchedule.shouldRecord(now, clockIsValid(), clockIsConfirmed()))
    {
        storageAppend();
    }
}

void loop()
{
    networkUpdate();
    measurementUpdate();
    webserverUpdate();

    delay(2);
}

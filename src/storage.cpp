
#include <Arduino.h>
#include <LittleFS.h>
#include <math.h>

#include "config.h"
#include "common.h"

static constexpr size_t HISTORY_SIZE = 180;

static Sample history[HISTORY_SIZE];
static size_t historyWrite = 0;
static size_t historyCount = 0;

void storageAddTrendSample(
    time_t timestamp,
    float pressure,
    float temperature)
{
    history[historyWrite] = {
        timestamp,
        pressure,
        temperature};

    historyWrite = (historyWrite + 1) % HISTORY_SIZE;

    if (historyCount < HISTORY_SIZE)
    {
        historyCount++;
    }
}

void storageCalculateTrend()
{
    if (historyCount < 30)
    {
        trendText = "COLETANDO";
        trendRate = NAN;
        return;
    }

    const size_t oldest =
        (historyWrite + HISTORY_SIZE - historyCount) % HISTORY_SIZE;

    const time_t firstTimestamp = history[oldest].timestamp;

    const time_t lastTimestamp =
        history[(historyWrite + HISTORY_SIZE - 1) % HISTORY_SIZE].timestamp;

    const double spanHours =
        difftime(lastTimestamp, firstTimestamp) / 3600.0;

    if (spanHours < 0.5)
    {
        trendText = "COLETANDO";
        trendRate = NAN;
        return;
    }

    double meanX = 0.0;
    double meanY = 0.0;

    for (size_t i = 0; i < historyCount; i++)
    {
        const Sample &sample =
            history[(oldest + i) % HISTORY_SIZE];

        meanX += difftime(sample.timestamp, firstTimestamp) / 3600.0;
        meanY += sample.pressure;
    }

    meanX /= historyCount;
    meanY /= historyCount;

    double numerator = 0.0;
    double denominator = 0.0;

    for (size_t i = 0; i < historyCount; i++)
    {
        const Sample &sample =
            history[(oldest + i) % HISTORY_SIZE];

        const double x =
            difftime(sample.timestamp, firstTimestamp) / 3600.0 - meanX;

        const double y = sample.pressure - meanY;

        numerator += x * y;
        denominator += x * x;
    }

    if (denominator <= 0.0)
    {
        trendRate = NAN;
        return;
    }

    trendRate = (numerator / denominator) * 3.0;

    if (trendRate > 0.5)
    {
        trendText = "SUBINDO";
    }
    else if (trendRate < -0.5)
    {
        trendText = "CAINDO";
    }
    else
    {
        trendText = "ESTAVEL";
    }
}

void storageBegin()
{
    if (!LittleFS.begin(false, "/littlefs", 10, "littlefs"))
    {
        fsReady = false;
        Serial.println("Falha ao montar LittleFS.");
        return;
    }

    fsReady = true;

    Serial.printf(
        "LittleFS: %u bytes totais, %u bytes utilizados.\n",
        (unsigned)LittleFS.totalBytes(),
        (unsigned)LittleFS.usedBytes());

    if (!LittleFS.exists(HISTORY_FILE))
    {
        File file = LittleFS.open(HISTORY_FILE, "w");

        if (file)
        {
            file.println("timestamp,pressure_hpa,temperature_c");
            file.close();
        }
    }

    File file = LittleFS.open(HISTORY_FILE, "r");

    if (!file)
    {
        Serial.println("Nao foi possivel abrir o historico.");
        return;
    }

    if (file.available())
    {
        file.readStringUntil('\n');
    }

    while (file.available())
    {
        String line = file.readStringUntil('\n');
        line.trim();

        const int firstComma = line.indexOf(',');
        const int secondComma = line.indexOf(',', firstComma + 1);

        if (firstComma < 0 || secondComma < 0)
        {
            continue;
        }

        const time_t timestamp =
            (time_t)line.substring(0, firstComma).toInt();

        const float pressure =
            line.substring(firstComma + 1, secondComma).toFloat();

        const float temperature =
            line.substring(secondComma + 1).toFloat();

        if (
            timestamp > 0 &&
            isfinite(pressure) &&
            isfinite(temperature))
        {
            storageAddTrendSample(
                timestamp,
                pressure,
                temperature);
        }
    }

    file.close();

    storageCalculateTrend();

    Serial.printf(
        "Historico recuperado: %u registros recentes.\n",
        (unsigned)historyCount);
}

void storageAppend()
{
    if (
        !fsReady ||
        !clockIsValid() ||
        !isfinite(pressureHpa) ||
        !isfinite(temperatureC))
    {
        return;
    }

    File file = LittleFS.open(HISTORY_FILE, "a");

    if (!file)
    {
        Serial.println("Falha ao abrir CSV para escrita.");
        return;
    }

    const time_t timestamp = time(nullptr);

    file.printf(
        "%ld,%.2f,%.2f\n",
        (long)timestamp,
        pressureHpa,
        temperatureC);

    file.close();

    storageAddTrendSample(
        timestamp,
        pressureHpa,
        temperatureC);

    storageCalculateTrend();
}

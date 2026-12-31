
#include <Arduino.h>
#include <LittleFS.h>
#include <math.h>

#include "config.h"
#include "common.h"
#include "history_policy.h"

static constexpr size_t HISTORY_SIZE = 180;

static Sample samples[HISTORY_SIZE];
static size_t historyWrite = 0;
static size_t historyCount = 0;

static history::DayIndex dayIndex;

void storageAddTrendSample(
    time_t timestamp,
    float pressure,
    float temperature)
{
    samples[historyWrite] = {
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

    const time_t firstTimestamp = samples[oldest].timestamp;

    const time_t lastTimestamp =
        samples[(historyWrite + HISTORY_SIZE - 1) % HISTORY_SIZE].timestamp;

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
            samples[(oldest + i) % HISTORY_SIZE];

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
            samples[(oldest + i) % HISTORY_SIZE];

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

const std::vector<long> &storageDays()
{
    return dayIndex.all();
}

String storageDayPath(long day)
{
    char path[32];
    history::formatDayPath(HISTORY_DIR, day, path, sizeof(path));
    return String(path);
}

static void loadDayIndex()
{
    dayIndex.clear();

    File dir = LittleFS.open(HISTORY_DIR);

    if (!dir || !dir.isDirectory())
    {
        Serial.println("Nao foi possivel abrir a pasta do historico.");
        return;
    }

    for (File file = dir.openNextFile(); file; file = dir.openNextFile())
    {
        long day = 0;

        if (!file.isDirectory() && history::parseDayFile(file.name(), day))
        {
            dayIndex.add(day);
        }
    }
}

static void loadTrendSamples(long day)
{
    File file = LittleFS.open(storageDayPath(day), "r");

    if (!file)
    {
        Serial.println("Nao foi possivel abrir o historico.");
        return;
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

    if (LittleFS.exists(LEGACY_HISTORY_FILE))
    {
        Serial.println(
            LittleFS.remove(LEGACY_HISTORY_FILE)
                ? "Historico da versao antiga removido."
                : "Falha ao remover historico da versao antiga.");
    }

    if (!LittleFS.exists(HISTORY_DIR) && !LittleFS.mkdir(HISTORY_DIR))
    {
        Serial.println("Falha ao criar a pasta do historico.");
    }

    Serial.printf(
        "LittleFS: %u bytes totais, %u bytes utilizados.\n",
        (unsigned)LittleFS.totalBytes(),
        (unsigned)LittleFS.usedBytes());

    loadDayIndex();

    // The trend uses the last 3 hours, which span at most two files.
    const std::vector<long> &days = dayIndex.all();

    for (size_t i = days.size() > 2 ? days.size() - 2 : 0; i < days.size(); i++)
    {
        loadTrendSamples(days[i]);
    }

    storageCalculateTrend();

    Serial.printf(
        "Historico recuperado: %u dias, %u registros recentes.\n",
        (unsigned)days.size(),
        (unsigned)historyCount);
}

// Removes at most one file per call, so cleaning never delays measurements.
static void removeExpiredDay(time_t now)
{
    long day = 0;

    if (!dayIndex.oldestExpired(now, RETENTION_DAYS, day))
    {
        return;
    }

    const String path = storageDayPath(day);

    if (LittleFS.remove(path) || !LittleFS.exists(path))
    {
        dayIndex.remove(day);
        Serial.printf("Historico expirado removido: %s\n", path.c_str());
    }
    else
    {
        Serial.printf("Falha ao remover %s. Nova tentativa em breve.\n", path.c_str());
    }
}

static void appendSample(time_t timestamp)
{
    if (!isfinite(pressureHpa) || !isfinite(temperatureC))
    {
        return;
    }

    const long day = history::dayOf(timestamp);

    File file = LittleFS.open(storageDayPath(day), "a");

    if (!file)
    {
        Serial.println("Falha ao abrir CSV para escrita.");
        return;
    }

    dayIndex.add(day);

    const size_t written = file.printf(
        "%ld,%.2f,%.2f\n",
        (long)timestamp,
        pressureHpa,
        temperatureC);

    file.close();

    if (written == 0)
    {
        Serial.println("Falha ao gravar medicao no CSV.");
        return;
    }

    storageAddTrendSample(
        timestamp,
        pressureHpa,
        temperatureC);

    storageCalculateTrend();
}

void storageAppend()
{
    if (!fsReady || !clockIsValid())
    {
        return;
    }

    const time_t now = time(nullptr);

    appendSample(now);

    // Runs even if the write failed, so a full flash can recover.
    removeExpiredDay(now);
}

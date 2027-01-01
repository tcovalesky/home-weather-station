
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <math.h>

#include "config.h"
#include "common.h"
#include "history_policy.h"

static WebServer server(80);

static constexpr size_t HISTORY_JSON_LIMIT = 180000;

static String latestJson()
{
    String json = "{";

    json += "\"sensor_ok\":";
    json += sensorReady ? "true" : "false";

    json += ",\"wifi_connected\":";
    json += WiFi.status() == WL_CONNECTED ? "true" : "false";

    json += ",\"time_synced\":";
    json += clockIsConfirmed() ? "true" : "false";

    json += ",\"ip\":\"";
    json += WiFi.localIP().toString();
    json += "\"";

    json += ",\"pressure_hpa\":";
    json += isfinite(pressureHpa)
                ? String(pressureHpa, 2)
                : "null";

    json += ",\"temperature_c\":";
    json += isfinite(temperatureC)
                ? String(temperatureC, 1)
                : "null";

    json += ",\"trend\":\"";
    json += trendText;
    json += "\"";

    json += ",\"trend_hpa_3h\":";
    json += isfinite(trendRate)
                ? String(trendRate, 2)
                : "null";

    json += ",\"timestamp\":";
    json += clockIsValid()
                ? String((long)time(nullptr))
                : "0";

    json += "}";

    return json;
}

// Appends the records of one day to the JSON array.
// Returns false when the response size limit is reached.
static bool appendDayJson(
    long day,
    time_t cutoff,
    String &json,
    bool &first)
{
    File file = LittleFS.open(storageDayPath(day), "r");

    if (!file)
    {
        return true;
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

        if (cutoff > 0 && timestamp < cutoff)
        {
            continue;
        }

        const float pressure =
            line.substring(firstComma + 1, secondComma).toFloat();

        const float temperature =
            line.substring(secondComma + 1).toFloat();

        if (!first)
        {
            json += ',';
        }

        first = false;

        json += "{\"timestamp\":";
        json += String((long)timestamp);

        json += ",\"pressure_hpa\":";
        json += String(pressure, 2);

        json += ",\"temperature_c\":";
        json += String(temperature, 1);

        json += "}";

        if (json.length() > HISTORY_JSON_LIMIT)
        {
            return false;
        }
    }

    return true;
}

static void handleHistory()
{
    if (!fsReady || storageDays().empty())
    {
        server.send(200, "application/json", "[]");
        return;
    }

    int hours = server.hasArg("hours")
                    ? server.arg("hours").toInt()
                    : 24;

    hours = constrain(hours, 1, 168);

    const time_t cutoff = clockIsValid()
                              ? time(nullptr) - (time_t)hours * 3600
                              : 0;

    // Without a valid clock, count back from the last recorded day.
    const long firstDay = cutoff > 0
                              ? history::dayOf(cutoff)
                              : storageDays().back() - (hours + 23) / 24;

    // Reserve everything up front: the Arduino String keeps its length in
    // 16 bits while growing, which corrupts content above 65535 bytes.
    String json;

    if (!json.reserve(HISTORY_JSON_LIMIT + 256))
    {
        server.send(
            500,
            "application/json",
            "{\"error\":\"Memoria insuficiente\"}");
        return;
    }

    json = "[";
    bool first = true;

    for (const long day : storageDays())
    {
        if (day >= firstDay && !appendDayJson(day, cutoff, json, first))
        {
            break;
        }
    }

    json += "]";

    server.send(200, "application/json", json);
}

// Joins the daily files into a single CSV while sending it.
static void handleHistoryCsv()
{
    if (!fsReady)
    {
        server.send(
            404,
            "text/plain",
            "Historico ainda indisponivel.");
        return;
    }

    static char buffer[4096];

    server.sendHeader(
        "Content-Disposition",
        "attachment; filename=barometer-history.csv");

    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/csv", "timestamp,pressure_hpa,temperature_c\n");

    // Copy: measurementUpdate() may add or remove days during the download.
    const std::vector<long> days = storageDays();

    for (const long day : days)
    {
        File file = LittleFS.open(storageDayPath(day), "r");

        while (file && file.available())
        {
            const size_t length =
                file.read((uint8_t *)buffer, sizeof(buffer));

            if (length == 0 || !server.client().connected())
            {
                break;
            }

            server.sendContent(buffer, length);
            measurementUpdate();
        }

        if (!server.client().connected())
        {
            return;
        }
    }

    server.sendContent("");
}

void webserverBegin()
{
    server.on("/", HTTP_GET, []()
              {
        if (!LittleFS.exists("/index.html")) {
            server.send(
                500,
                "text/plain; charset=utf-8",
                "index.html nao encontrado. Envie a imagem LittleFS."
            );
            return;
        }

        File file = LittleFS.open("/index.html", "r");

        server.streamFile(
            file,
            "text/html; charset=utf-8"
        );

        file.close(); });

    server.on("/api/latest", HTTP_GET, []()
              { server.send(
                    200,
                    "application/json",
                    latestJson()); });

    server.on("/api/history", HTTP_GET, handleHistory);

    server.on("/history.csv", HTTP_GET, handleHistoryCsv);

    server.onNotFound([]()
                      { server.send(
                            404,
                            "text/plain; charset=utf-8",
                            "Pagina nao encontrada."); });

    server.begin();

    Serial.println("Servidor HTTP iniciado na porta 80.");
}

void webserverUpdate()
{
    server.handleClient();
}

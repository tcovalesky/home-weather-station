
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <math.h>

#include "config.h"
#include "common.h"

static WebServer server(80);

static String latestJson()
{
    String json = "{";

    json += "\"sensor_ok\":";
    json += sensorReady ? "true" : "false";

    json += ",\"wifi_connected\":";
    json += WiFi.status() == WL_CONNECTED ? "true" : "false";

    json += ",\"time_synced\":";
    json += clockIsValid() ? "true" : "false";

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

static void handleHistory()
{
    if (!fsReady || !LittleFS.exists(HISTORY_FILE))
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

    File file = LittleFS.open(HISTORY_FILE, "r");

    if (!file)
    {
        server.send(
            500,
            "application/json",
            "{\"error\":\"Falha ao ler historico\"}");
        return;
    }

    String json = "[";
    bool first = true;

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

        if (json.length() > 180000)
        {
            break;
        }
    }

    file.close();

    json += "]";

    server.send(200, "application/json", json);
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

    server.on("/history.csv", HTTP_GET, []()
              {
        if (!fsReady || !LittleFS.exists(HISTORY_FILE)) {
            server.send(
                404,
                "text/plain",
                "Historico ainda indisponivel."
            );
            return;
        }

        File file = LittleFS.open(HISTORY_FILE, "r");

        server.sendHeader(
            "Content-Disposition",
            "attachment; filename=barometer-history.csv"
        );

        server.streamFile(file, "text/csv");

        file.close(); });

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

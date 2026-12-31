#pragma once

#include <Arduino.h>
#include <time.h>
#include <vector>

struct Sample
{
    time_t timestamp;
    float pressure;
    float temperature;
};

extern bool sensorReady;
extern bool fsReady;

extern float pressureHpa;
extern float temperatureC;

extern String trendText;
extern float trendRate;

// Samples the sensor and records history when due. Call it often.
void measurementUpdate();

void sensorBegin();
void sensorUpdate();

void storageBegin();
void storageAppend();
void storageAddTrendSample(time_t timestamp, float pressure, float temperature);
void storageCalculateTrend();
const std::vector<long> &storageDays();
String storageDayPath(long day);

void networkBegin();
void networkUpdate();

void webserverBegin();
void webserverUpdate();

// The board has some plausible time, possibly kept from before a restart.
bool clockIsValid();

// The time was confirmed by the internet since the last boot.
bool clockIsConfirmed();

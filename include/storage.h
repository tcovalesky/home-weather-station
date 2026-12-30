#pragma once

void storageBegin();
void storageAppend();
void storageAddTrendSample(
    time_t timestamp,
    float pressure,
    float temperature);
void storageCalculateTrend();
#pragma once

#include <Arduino.h>

#include "secrets.h"

static constexpr int I2C_SDA_PIN = 8;
static constexpr int I2C_SCL_PIN = 9;
static constexpr uint32_t I2C_FREQUENCY = 100000;

static constexpr uint32_t SAMPLE_INTERVAL_MS = 1000;
static constexpr uint32_t LOG_INTERVAL_MS = 60000;

static constexpr float PRESSURE_FACTOR = 1.01119f;

// One CSV file per UTC day, without header.
static constexpr char HISTORY_DIR[] = "/history";
static constexpr int RETENTION_DAYS = 90;

// Single-file history written by older versions, removed on boot.
static constexpr char LEGACY_HISTORY_FILE[] = "/history.csv";

static constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 15000;

// Until the time is confirmed, ask again at this interval.
static constexpr uint32_t NTP_RETRY_INTERVAL_MS = 60000;
// After that, correct the clock at this interval.
static constexpr uint32_t NTP_SYNC_INTERVAL_MS = 3600000;
// How long to wait for confirmation before recording with an old time.
static constexpr uint32_t CLOCK_GRACE_MS = 60000;

static constexpr char NTP_SERVER_1[] = "pool.ntp.org";
static constexpr char NTP_SERVER_2[] = "time.google.com";
static constexpr char TIMEZONE[] = "BRT3";
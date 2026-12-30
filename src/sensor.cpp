#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <Adafruit_BMP280.h>

#include "config.h"
#include "common.h"

static Adafruit_BMP280 bmp(&Wire);

void sensorBegin()
{
    Wire.begin(
        I2C_SDA_PIN,
        I2C_SCL_PIN,
        I2C_FREQUENCY);

    if (!bmp.begin(0x76))
    {
        if (!bmp.begin(0x77))
        {
            sensorReady = false;
            Serial.println("BMP280 nao encontrado.");
            return;
        }
    }

    bmp.setSampling(
        Adafruit_BMP280::MODE_NORMAL,
        Adafruit_BMP280::SAMPLING_X2,
        Adafruit_BMP280::SAMPLING_X16,
        Adafruit_BMP280::FILTER_X16,
        Adafruit_BMP280::STANDBY_MS_500);

    sensorReady = true;

    Serial.println("BMP280 inicializado.");
}

void sensorUpdate()
{
    if (!sensorReady)
    {
        return;
    }

    const float pressure =
        (bmp.readPressure() / 100.0f) * PRESSURE_FACTOR;

    const float temperature = bmp.readTemperature();

    if (
        isfinite(pressure) &&
        isfinite(temperature) &&
        pressure > 300.0f &&
        pressure < 1200.0f)
    {
        pressureHpa = pressure;
        temperatureC = temperature;
    }
}
// src/sensors/ds18b20_sensor.h
#pragma once

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

bool  ds18b20_init(void);
float ds18b20_read_temp(void);
bool  ds18b20_is_valid(float temp);
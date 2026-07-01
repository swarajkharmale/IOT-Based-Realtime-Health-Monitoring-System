// src/display/oled_display.h
#pragma once

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include "../shared/shared_data.h"

bool oled_init(void);
void oled_show_startup(void);
void oled_show_no_finger(void);
void oled_show_measuring(uint8_t progress);
void oled_show_health_screen(HealthData_t *data);  // Screen 1
void oled_show_ecg_screen(HealthData_t *data);     // Screen 2
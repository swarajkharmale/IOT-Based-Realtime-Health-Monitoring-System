// src/sensors/ds3231_rtc.h
#pragma once

#include <Arduino.h>
#include <RTClib.h>
#include "../shared/shared_data.h"

// Time string formats
#define TIME_FORMAT_SHORT   0   // HH:MM:SS
#define TIME_FORMAT_FULL    1   // DD/MM/YYYY HH:MM:SS

bool rtc_init(void);
bool rtc_is_running(void);
void rtc_get_time(char *buf, uint8_t buf_size, uint8_t format);
void rtc_set_time(uint16_t year,  uint8_t month,  uint8_t day,
                  uint8_t hour,   uint8_t minute,  uint8_t second);
bool rtc_needs_set(void);
bool rtc_sync_with_ntp(void);
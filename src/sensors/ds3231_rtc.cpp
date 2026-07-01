// src/sensors/ds3231_rtc.cpp
#include "ds3231_rtc.h"
#include "../shared/shared_data.h"
#include "config.h"
// Add to existing ds3231_rtc.cpp
#include <time.h>
#include "esp_sntp.h"


static RTC_DS3231 rtc;
static bool       rtc_initialized = false;

// ── Init ──────────────────────────────────────────────
bool rtc_init(void) {
    if (xSemaphoreTake(g_i2c_mutex,
                       pdMS_TO_TICKS(1000)) != pdTRUE) {
        Serial.println("[RTC] I2C mutex timeout");
        return false;
    }

    bool found = rtc.begin();

    if (!found) {
        xSemaphoreGive(g_i2c_mutex);
        Serial.println("[RTC] DS3231 not found on I2C!");
        return false;
    }

    // Check if RTC lost power and needs time set
    if (rtc.lostPower()) {
        Serial.println("[RTC] Lost power — setting compile time");
        // Set to compile time automatically
        // This is approximate but good enough
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }

    xSemaphoreGive(g_i2c_mutex);
    rtc_initialized = true;
    Serial.println("[RTC] DS3231 Init OK");
    return true;
}

// ── Check if running ──────────────────────────────────
bool rtc_is_running(void) {
    return rtc_initialized;
}

// ── Check if time needs setting ───────────────────────
bool rtc_needs_set(void) {
    if (!rtc_initialized) return true;

    if (xSemaphoreTake(g_i2c_mutex,
                       pdMS_TO_TICKS(50)) != pdTRUE)
        return false;

    bool lost = rtc.lostPower();
    xSemaphoreGive(g_i2c_mutex);
    return lost;
}

// ── Get formatted time string ─────────────────────────
void rtc_get_time(char *buf, uint8_t buf_size, uint8_t format) {
    if (!rtc_initialized || buf == NULL) {
        strncpy(buf, "--:--:--", buf_size - 1);
        buf[buf_size - 1] = '\0';
        return;
    }

    if (xSemaphoreTake(g_i2c_mutex,
                       pdMS_TO_TICKS(50)) != pdTRUE) {
        strncpy(buf, "--:--:--", buf_size - 1);
        buf[buf_size - 1] = '\0';
        return;
    }

    DateTime now = rtc.now();
    xSemaphoreGive(g_i2c_mutex);

    if (format == TIME_FORMAT_SHORT) {
        // HH:MM:SS
        snprintf(buf, buf_size,
            "%02d:%02d:%02d",
            now.hour(),
            now.minute(),
            now.second()
        );
    } else {
        // DD/MM/YYYY HH:MM:SS
        snprintf(buf, buf_size,
            "%02d/%02d/%04d %02d:%02d:%02d",
            now.day(),
            now.month(),
            now.year(),
            now.hour(),
            now.minute(),
            now.second()
        );
    }
}

// ── Manually set time ─────────────────────────────────
// Call this once if RTC time is wrong
void rtc_set_time(uint16_t year,  uint8_t month,  uint8_t day,
                  uint8_t  hour,  uint8_t minute,  uint8_t second) {
    if (!rtc_initialized) return;

    if (xSemaphoreTake(g_i2c_mutex,
                       pdMS_TO_TICKS(100)) != pdTRUE) return;

    rtc.adjust(DateTime(year, month, day,
                        hour, minute, second));
    xSemaphoreGive(g_i2c_mutex);

    Serial.printf("[RTC] Time set to %04d/%02d/%02d "
                  "%02d:%02d:%02d\n",
        year, month, day, hour, minute, second);
}

// ── Sync DS3231 with NTP server ───────────────────────
// Call this ONCE after WiFi connects
bool rtc_sync_with_ntp(void) {
    if (!rtc_initialized) {
        Serial.println("[RTC] Cannot sync — RTC not initialized");
        return false;
    }

    Serial.println("[RTC] Starting NTP sync...");

    // Configure NTP
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC,
               NTP_SERVER1, NTP_SERVER2);

    // Wait for time to be set
    struct tm timeinfo;
    uint32_t start = millis();

    while (!getLocalTime(&timeinfo)) {
        if (millis() - start > NTP_SYNC_TIMEOUT_MS) {
            Serial.println("[RTC] NTP sync TIMEOUT");
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(500));
        Serial.print(".");
    }

    Serial.println();
    Serial.printf("[RTC] NTP time received: "
                  "%04d-%02d-%02d %02d:%02d:%02d\n",
        timeinfo.tm_year + 1900,
        timeinfo.tm_mon + 1,
        timeinfo.tm_mday,
        timeinfo.tm_hour,
        timeinfo.tm_min,
        timeinfo.tm_sec
    );

    // ── Write NTP time into DS3231 ────────────────────
    if (xSemaphoreTake(g_i2c_mutex,
                       pdMS_TO_TICKS(1000)) != pdTRUE) {
        Serial.println("[RTC] I2C mutex timeout during sync");
        return false;
    }

    rtc.adjust(DateTime(
        timeinfo.tm_year + 1900,
        timeinfo.tm_mon + 1,
        timeinfo.tm_mday,
        timeinfo.tm_hour,
        timeinfo.tm_min,
        timeinfo.tm_sec
    ));

    xSemaphoreGive(g_i2c_mutex);

    Serial.println("[RTC] DS3231 synced with NTP successfully");
    return true;
}
// src/tasks/task_rtc.cpp
#include "task_rtc.h"
#include "../sensors/ds3231_rtc.h"
#include "../shared/shared_data.h"
#include "config.h"

void RTC_Task(void *pvParam) {
    Serial.println("[TASK_RTC] Started");

    // Init with retry
    while (!rtc_init()) {
        Serial.println("[TASK_RTC] Retrying in 2s...");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    char time_buf[20];
    char full_buf[20];

    while (1) {
        // ── Read short time HH:MM:SS ──────────────────
        rtc_get_time(time_buf, sizeof(time_buf),
                     TIME_FORMAT_SHORT);

        // ── Read full timestamp for logging ──────────
        rtc_get_time(full_buf, sizeof(full_buf),
                     TIME_FORMAT_FULL);

        // ── Update shared data ────────────────────────
        if (xSemaphoreTake(g_health_mutex,
                           pdMS_TO_TICKS(50)) == pdTRUE) {
            strncpy(g_health.timestamp,
                    time_buf,
                    sizeof(g_health.timestamp) - 1);
            g_health.timestamp[
                sizeof(g_health.timestamp) - 1] = '\0';
            g_health.time_valid = true;
            xSemaphoreGive(g_health_mutex);
        }

        Serial.printf("[RTC] %s\n", full_buf);

        // Update every second
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
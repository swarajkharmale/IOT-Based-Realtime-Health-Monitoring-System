// src/tasks/task_display.cpp
#include "task_display.h"
#include "../display/oled_display.h"
#include "../shared/shared_data.h"
#include "config.h"

typedef enum {
    SCREEN_HEALTH,      // HR, SpO2, Temp, ECG status
    SCREEN_ECG_MONITOR, // ECG lead status + time placeholder
    SCREEN_COUNT
} Screen_t;

void Display_Task(void *pvParam) {
    Serial.println("[TASK_DISPLAY] Started");

    while (!oled_init()) {
        Serial.println("[TASK_DISPLAY] OLED retry...");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    Screen_t     current_screen = SCREEN_HEALTH;
    TickType_t   screen_timer   = xTaskGetTickCount();
    HealthData_t local;

    while (1) {
        // Snapshot shared data — never hold mutex during draw
        if (xSemaphoreTake(g_health_mutex,
                           pdMS_TO_TICKS(20)) == pdTRUE) {
            local = g_health;
            xSemaphoreGive(g_health_mutex);
        }

        // Rotate screen every 4 seconds
        if ((xTaskGetTickCount() - screen_timer) >
             pdMS_TO_TICKS(SCREEN_ROTATE_MS)) {
            current_screen = (Screen_t)
                ((current_screen + 1) % SCREEN_COUNT);
            screen_timer = xTaskGetTickCount();
        }

        // Draw current screen
        switch (current_screen) {
            case SCREEN_HEALTH:
                oled_show_health_screen(&local);
                break;
            case SCREEN_ECG_MONITOR:
                oled_show_ecg_screen(&local);
                break;
            default:
                break;
        }

        vTaskDelay(pdMS_TO_TICKS(DISPLAY_REFRESH_MS));
    }
}
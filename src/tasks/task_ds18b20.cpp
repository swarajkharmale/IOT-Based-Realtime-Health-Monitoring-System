// src/tasks/task_ds18b20.cpp
#include "task_ds18b20.h"
#include "../sensors/ds18b20_sensor.h"
#include "../shared/shared_data.h"
#include "config.h"

void DS18B20_Task(void *pvParam) {
    Serial.println("[TASK_DS18B20] Started");

    // Init with retry
    while (!ds18b20_init()) {
        Serial.println("[TASK_DS18B20] Retrying in 2s...");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    while (1) {
        // Read temperature
        // ds18b20_read_temp() internally waits 750ms
        // using vTaskDelay so other tasks run freely
        float temp = ds18b20_read_temp();

        // Update shared data
        if (xSemaphoreTake(g_health_mutex,
                           pdMS_TO_TICKS(50)) == pdTRUE) {
            if (ds18b20_is_valid(temp)) {
                g_health.temperature = temp;
                g_health.temp_valid  = true;
            } else {
                g_health.temp_valid  = false;
            }
            xSemaphoreGive(g_health_mutex);
        }

        // Wait before next reading
        // Total cycle = 750ms conversion + 4250ms wait = 5s
        vTaskDelay(pdMS_TO_TICKS(TEMP_READ_MS - 750));
    }
}
// src/tasks/task_sim800l.cpp
#include "task_sim800l.h"
#include "../comms/sim800l_manager.h"
#include "../shared/shared_data.h"
#include "config.h"

void SIM800L_Task(void *pvParam) {
    Serial.println("[TASK_SIM800L] Started");

    // Init with retry
    while (!sim800l_init()) {
        Serial.println("[TASK_SIM800L] Retry init in 5s...");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
        // ── Update shared status once ready ────────────────
    if (xSemaphoreTake(g_health_mutex,
                       pdMS_TO_TICKS(50)) == pdTRUE) {
        g_health.sim800l_ready = true;
        xSemaphoreGive(g_health_mutex);
    }

    Alert_t alert;

    while (1) {
        if (xQueueReceive(g_alert_queue, &alert,
                         portMAX_DELAY) == pdTRUE) {

            Serial.printf("[TASK_SIM800L] Processing alert: %s\n",
                          alert.message);

            bool sent = sim800l_send_sms(
                ALERT_PHONE_NUMBER,
                alert.message
            );

            if (!sent) {
                Serial.println("[TASK_SIM800L] SMS failed");

                // Mark not ready if send fails repeatedly
                // (simple heuristic — could be more robust)
                if (xSemaphoreTake(g_health_mutex,
                                   pdMS_TO_TICKS(50)) == pdTRUE) {
                    g_health.sim800l_ready = sim800l_is_ready();
                    xSemaphoreGive(g_health_mutex);
                }
            }
        }
    }

    // while (1) {
    //     // ── Block here until an alert arrives ──────────
    //     // Zero CPU usage while waiting
    //     if (xQueueReceive(g_alert_queue, &alert,
    //                      portMAX_DELAY) == pdTRUE) {

    //         Serial.printf("[TASK_SIM800L] Processing alert: %s\n",
    //                       alert.message);

    //         bool sent = sim800l_send_sms(
    //             ALERT_PHONE_NUMBER,
    //             alert.message
    //         );

    //         if (!sent) {
    //             Serial.println(
    //                 "[TASK_SIM800L] SMS failed — "
    //                 "alert dropped, continuing"
    //             );
    //             // Could re-queue here, but avoid infinite
    //             // retry loops blocking future alerts
    //         }
    //     }
    // }
}
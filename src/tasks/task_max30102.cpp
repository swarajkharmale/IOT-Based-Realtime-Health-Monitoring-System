// src/tasks/task_max30102.cpp
#include "task_max30102.h"
#include "../sensors/max30102_sensor.h"
#include "../shared/shared_data.h"
#include "../display/oled_display.h"
#include "config.h"

void MAX30102_Task(void *pvParam) {
    Serial.println("[TASK_MAX30102] Started");

    // Init sensor
    while (!max30102_init()) {
        Serial.println("[TASK_MAX30102] Retrying init in 2s...");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    uint8_t sample_count = 0;

    while (1) {
        // ── Check finger presence ─────────────────────
        if (!max30102_finger_present()) {

            // Update shared data — no finger
            if (xSemaphoreTake(g_health_mutex,
                               pdMS_TO_TICKS(50)) == pdTRUE) {
                g_health.finger_detected = false;
                g_health.hr_valid        = false;
                g_health.spo2_valid      = false;
                xSemaphoreGive(g_health_mutex);
            }

            sample_count = 0;
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }

        // ── Finger present — show progress ───────────
        // Update progress on display while collecting
        sample_count++;
        uint8_t progress = (sample_count % 10) * 10;
        oled_show_measuring(progress);

        // ── Read + Calculate ─────────────────────────
        // This takes ~1 second (100 samples × 10ms)
        // Task yields during each sample collection
        MAX30102_Result_t result = max30102_read_and_calculate();

        // ── Write results to shared data ──────────────
        if (xSemaphoreTake(g_health_mutex,
                           pdMS_TO_TICKS(100)) == pdTRUE) {

            g_health.finger_detected = result.finger_detected;
            g_health.hr_valid        = result.hr_valid;
            g_health.spo2_valid      = result.spo2_valid;
            g_health.signal_strength = result.signal_strength;

            // Only update if valid — keep last good reading
            if (result.hr_valid)
                g_health.heart_rate = result.heart_rate;
            if (result.spo2_valid)
                g_health.spo2 = result.spo2;

            // Update PPG pulse timing for PTT calculation // ── Store PPG pulse time for PTT ──────────────
            if (result.pulse_time_valid) {
                g_health.ppg_pulse_time  = result.pulse_time_ms;
                g_health.ppg_pulse_valid = true;
            }
            
            xSemaphoreGive(g_health_mutex);
        }

        // Log to serial
        Serial.printf("[MAX30102] HR: %.1f BPM  SpO2: %.1f%%  "
                      "HR_valid:%d  SpO2_valid:%d  Sig:%d%%\n",
            result.heart_rate, result.spo2,
            result.hr_valid,   result.spo2_valid,
            result.signal_strength);

        // Small delay between calculations
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
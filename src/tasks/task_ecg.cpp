// src/tasks/task_ecg.cpp
#include "task_ecg.h"
#include "../sensors/ecg_sensor.h"
#include "../shared/shared_data.h"
#include "config.h"

// ── PTT Blood Pressure placeholder ───────────────────
// Will implement full algorithm after MQTT visualization
static void calculate_bp_ptt(uint32_t ecg_r_peak_ms,
                              uint32_t ppg_pulse_ms) {
    if (!BP_CALIBRATED) return;     // skip until calibrated

    float ptt = (float)(ppg_pulse_ms - ecg_r_peak_ms);
    if (ptt <= 0 || ptt > 500) return;  // invalid PTT

    // Placeholder formula — needs personal calibration
    // Real formula derived from calibration with BP cuff
    float systolic  = BP_SYS_OFFSET - (ptt * 0.5f);
    float diastolic = BP_DIA_OFFSET - (ptt * 0.3f);

    if (xSemaphoreTake(g_health_mutex,
                       pdMS_TO_TICKS(10)) == pdTRUE) {
        g_health.ptt_ms      = ptt;
        g_health.systolic_bp = systolic;
        g_health.diastolic_bp = diastolic;
        g_health.bp_valid    = true;
        xSemaphoreGive(g_health_mutex);
    }
}

void ECG_Task(void *pvParam) {
    Serial.println("[TASK_ECG] Started");

    // Init ECG sensor
    ecg_init();

    TickType_t xLastWake = xTaskGetTickCount();

    while (1) {
        // ── Read sample — must finish within 4ms ──────
        ECG_Sample_t sample = ecg_read_sample();

        // ── Update shared data ────────────────────────
        if (xSemaphoreTake(g_health_mutex,
                           pdMS_TO_TICKS(2)) == pdTRUE) {

            g_health.ecg_sample       = sample.sample;
            g_health.ecg_lead_connected = sample.lead_connected;
            g_health.ecg_valid        = sample.lead_connected;

            // Store R-peak time for PTT calculation
            if (sample.r_peak_detected) {
                g_health.ecg_r_peak_time = sample.r_peak_time_ms;

                // Attempt PTT BP calculation
                // PPG pulse time comes from MAX30102 task
                // placeholder — will wire up properly later
                calculate_bp_ptt(
                    sample.r_peak_time_ms,
                    g_health.ecg_r_peak_time  // placeholder
                );
            }

            xSemaphoreGive(g_health_mutex);
        }

        // ── Send to ECG queue for display ─────────────
        // Non-blocking — drop if queue full
        // Display task drains this queue
        if (sample.lead_connected) {
            xQueueSend(g_ecg_queue, &sample.sample, 0);
        }

        // ── Strict 4ms timing ─────────────────────────
        vTaskDelayUntil(&xLastWake,
                        pdMS_TO_TICKS(ECG_SAMPLE_MS));
    }
}
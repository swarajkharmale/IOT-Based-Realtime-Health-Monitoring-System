// src/tasks/task_bp.cpp
#include "task_bp.h"
#include "../shared/shared_data.h"
#include "config.h"
#include <math.h>

// ── PTT smoothing buffer ───────────────────────────────
static float ptt_buffer[BP_PTT_SMOOTH_COUNT] = {0};
static uint8_t ptt_buf_idx  = 0;
static uint8_t ptt_buf_count = 0;   // how many valid readings

// ── Track which beats we've already used ──────────────
// Prevents using same R-peak or PPG pulse twice
static uint32_t last_used_ecg_time = 0;
static uint32_t last_used_ppg_time = 0;

// ── Add PTT to smoothing buffer ───────────────────────
static void ptt_buffer_add(float ptt_ms) {
    ptt_buffer[ptt_buf_idx] = ptt_ms;
    ptt_buf_idx = (ptt_buf_idx + 1) % BP_PTT_SMOOTH_COUNT;
    if (ptt_buf_count < BP_PTT_SMOOTH_COUNT)
        ptt_buf_count++;
}

// ── Get smoothed PTT average ──────────────────────────
static float ptt_buffer_average(void) {
    if (ptt_buf_count == 0) return 0;
    float sum = 0;
    for (uint8_t i = 0; i < ptt_buf_count; i++)
        sum += ptt_buffer[i];
    return sum / ptt_buf_count;
}

// ── Apply calibration formula ─────────────────────────
static void calculate_bp_from_ptt(float ptt_ms,
                                   float *sys_out,
                                   float *dia_out) {
    // Logarithmic model — more physiologically accurate
    // than linear for PTT-BP relationship
    float ln_ptt = logf(ptt_ms);

    *sys_out = BP_SYS_CONST_A + (BP_SYS_CONST_B * ln_ptt);
    *dia_out = BP_DIA_CONST_A + (BP_DIA_CONST_B * ln_ptt);

    // Clamp to physiological limits
    // Real BP outside these ranges is life-threatening
    if (*sys_out > 200.0f) *sys_out = 200.0f;
    if (*sys_out < 60.0f)  *sys_out = 60.0f;
    if (*dia_out > 130.0f) *dia_out = 130.0f;
    if (*dia_out < 40.0f)  *dia_out = 40.0f;
}

// ── BP Task ───────────────────────────────────────────
void BP_Task(void *pvParam) {
    Serial.println("[TASK_BP] Started");

    uint32_t ecg_time = 0;
    uint32_t ppg_time = 0;

    while (1) {
        // ── Snapshot timing values from shared data ────
        if (xSemaphoreTake(g_health_mutex,
                           pdMS_TO_TICKS(20)) == pdTRUE) {
            ecg_time = g_health.ecg_r_peak_time;
            ppg_time = g_health.ppg_pulse_time;
            xSemaphoreGive(g_health_mutex);
        }

        // ── Check both timestamps are fresh and new ───
        bool ecg_fresh = (ecg_time != last_used_ecg_time) &&
                         (ecg_time != 0);
        bool ppg_fresh = (ppg_time != last_used_ppg_time) &&
                         (ppg_time != 0);

        if (ecg_fresh && ppg_fresh) {
            // ── Validate timing relationship ──────────
            // PPG pulse must come AFTER R-peak
            // and within physiological window
            if (ppg_time > ecg_time) {
                uint32_t raw_ptt = ppg_time - ecg_time;

                if (raw_ptt >= PTT_MIN_MS &&
                    raw_ptt <= PTT_MAX_MS) {

                    // Valid PTT — add to smooth buffer
                    ptt_buffer_add((float)raw_ptt);
                    last_used_ecg_time = ecg_time;
                    last_used_ppg_time = ppg_time;

                    float smooth_ptt = ptt_buffer_average();
                    float systolic, diastolic;
                    calculate_bp_from_ptt(smooth_ptt,
                                          &systolic,
                                          &diastolic);

                    // ── Update shared data ─────────────
                    if (xSemaphoreTake(g_health_mutex,
                                       pdMS_TO_TICKS(20))
                                       == pdTRUE) {
                        g_health.ptt_ms       = smooth_ptt;
                        g_health.systolic_bp  = systolic;
                        g_health.diastolic_bp = diastolic;
                        g_health.bp_valid     = true;
                        xSemaphoreGive(g_health_mutex);
                    }

                    Serial.printf(
                        "[BP] PTT:%.0fms (raw:%lu) "
                        "→ Sys:%.0f Dia:%.0f [ESTIMATED]\n",
                        smooth_ptt, raw_ptt,
                        systolic, diastolic
                    );

                } else {
                    // PTT out of range — noise or mismatch
                    Serial.printf(
                        "[BP] PTT out of range: %lums "
                        "(valid: %d-%dms) — skipped\n",
                        raw_ptt, PTT_MIN_MS, PTT_MAX_MS
                    );
                    last_used_ecg_time = ecg_time;
                    last_used_ppg_time = ppg_time;
                }

            } else if (ppg_time < ecg_time) {
                // PPG came before ECG — different beats
                // Mark ECG as used, wait for next PPG
                last_used_ecg_time = ecg_time;
                Serial.println(
                    "[BP] PPG before ECG — waiting for next beat"
                );
            }
        }

        // Run at 10Hz — fast enough to catch each beat
        // without burning CPU
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
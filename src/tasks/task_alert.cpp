// src/tasks/task_alert.cpp
#include "task_alert.h"
#include "../shared/shared_data.h"
#include "config.h"
#include <string.h>

// ── Track active state of each alert type ─────────────
// This is what makes alerts "edge-triggered" instead
// of spamming every check cycle
typedef struct {
    bool     currently_active;
    uint32_t last_sms_sent_ms;
} AlertState_t;

static AlertState_t alert_states[ALERT_TYPE_COUNT] = {0};

// ── Build alert message text ──────────────────────────
static void build_alert_message(char *buf, uint16_t size,
                                 AlertType_t type,
                                 bool resolved,
                                 HealthData_t *d) {
    const char *prefix = resolved ? "RESOLVED" : "ALERT";

    switch (type) {
        case ALERT_TYPE_SPO2_LOW:
            snprintf(buf, size,
                "%s: Low SpO2 %.1f%% HR:%.0f Temp:%.1fC Time:%s",
                prefix, d->spo2, d->heart_rate,
                d->temperature, d->timestamp);
            break;

        case ALERT_TYPE_HR_HIGH:
            snprintf(buf, size,
                "%s: High HR %.0f BPM SpO2:%.1f%% Time:%s",
                prefix, d->heart_rate, d->spo2, d->timestamp);
            break;

        case ALERT_TYPE_HR_LOW:
            snprintf(buf, size,
                "%s: Low HR %.0f BPM SpO2:%.1f%% Time:%s",
                prefix, d->heart_rate, d->spo2, d->timestamp);
            break;

        case ALERT_TYPE_TEMP_HIGH:
            snprintf(buf, size,
                "%s: Fever %.1fC HR:%.0f Time:%s",
                prefix, d->temperature, d->heart_rate, d->timestamp);
            break;

        case ALERT_TYPE_TEMP_CRITICAL:
            snprintf(buf, size,
                "%s: HIGH FEVER %.1fC - Seek help. Time:%s",
                prefix, d->temperature, d->timestamp);
            break;

        case ALERT_TYPE_ECG_LEAD_OFF:
            snprintf(buf, size,
                "%s: ECG lead disconnected. Time:%s",
                prefix, d->timestamp);
            break;

        default:
            snprintf(buf, size, "%s: Unknown alert", prefix);
            break;
    }
}

// ── Process one alert type — edge detection + cooldown ──
static void process_alert(AlertType_t type,
                          AlertSeverity_t severity,
                          bool condition_active,
                          HealthData_t *data) {
    AlertState_t *state = &alert_states[type];
    uint32_t now = millis();

    // ── Condition just STARTED (edge: false → true) ────
    // ── Condition just STARTED (edge: false → true) ────
if (condition_active && !state->currently_active) {
    state->currently_active = true;
    state->last_sms_sent_ms = now;

    Alert_t alert;
    memset(&alert, 0, sizeof(Alert_t));
    alert.type     = type;
    alert.severity = severity;
    alert.resolved = false;
    build_alert_message(alert.message,
                        sizeof(alert.message),
                        type, false, data);

    xQueueSend(g_alert_queue, &alert, 0);
    Serial.printf("[ALERT] NEW: %s\n", alert.message);
}

// ── Condition still active — check cooldown resend ──
else if (condition_active && state->currently_active) {
    if ((now - state->last_sms_sent_ms) >
         ALERT_SMS_COOLDOWN_MS) {
        state->last_sms_sent_ms = now;

        Alert_t alert;
        memset(&alert, 0, sizeof(Alert_t));
        alert.type     = type;
        alert.severity = severity;
        alert.resolved = false;
        build_alert_message(alert.message,
                            sizeof(alert.message),
                            type, false, data);

        xQueueSend(g_alert_queue, &alert, 0);
        Serial.printf("[ALERT] STILL ACTIVE (resend): %s\n",
                      alert.message);
    }
}

// ── Condition just RESOLVED (edge: true → false) ───
else if (!condition_active && state->currently_active) {
    state->currently_active = false;
    state->last_sms_sent_ms = now;

    Alert_t alert;
    memset(&alert, 0, sizeof(Alert_t));
    alert.type     = type;
    alert.severity = ALERT_SEVERITY_INFO;
    alert.resolved = true;
    build_alert_message(alert.message,
                        sizeof(alert.message),
                        type, true, data);

    xQueueSend(g_alert_queue, &alert, 0);
    Serial.printf("[ALERT] RESOLVED: %s\n", alert.message);
}

    // ── Condition not active, wasn't active — nothing ───
}

// ── Alert Task ────────────────────────────────────────
void Alert_Task(void *pvParam) {
    Serial.println("[TASK_ALERT] Started");

    HealthData_t local;

    while (1) {
        // Snapshot current health data
        if (xSemaphoreTake(g_health_mutex,
                           pdMS_TO_TICKS(50)) == pdTRUE) {
            local = g_health;
            xSemaphoreGive(g_health_mutex);
        }

        // ── SpO2 Low — only evaluate if reading is valid ──
        process_alert(
            ALERT_TYPE_SPO2_LOW,
            ALERT_SEVERITY_CRITICAL,
            local.spo2_valid && local.spo2 < ALERT_SPO2_CRITICAL_LOW,
            &local
        );

        // ── Heart Rate High ────────────────────────────
        process_alert(
            ALERT_TYPE_HR_HIGH,
            ALERT_SEVERITY_WARNING,
            local.hr_valid && local.heart_rate > ALERT_HR_CRITICAL_HIGH,
            &local
        );

        // ── Heart Rate Low ─────────────────────────────
        process_alert(
            ALERT_TYPE_HR_LOW,
            ALERT_SEVERITY_CRITICAL,
            local.hr_valid && local.heart_rate < ALERT_HR_CRITICAL_LOW,
            &local
        );

        // ── Temperature High (fever) ───────────────────
        process_alert(
            ALERT_TYPE_TEMP_HIGH,
            ALERT_SEVERITY_WARNING,
            local.temp_valid &&
                local.temperature > ALERT_TEMP_WARNING_HIGH &&
                local.temperature <= ALERT_TEMP_CRITICAL_HIGH,
            &local
        );

        // ── Temperature Critical ───────────────────────
        process_alert(
            ALERT_TYPE_TEMP_CRITICAL,
            ALERT_SEVERITY_CRITICAL,
            local.temp_valid &&
                local.temperature > ALERT_TEMP_CRITICAL_HIGH,
            &local
        );

        // ── ECG Lead Off ────────────────────────────────
        process_alert(
            ALERT_TYPE_ECG_LEAD_OFF,
            ALERT_SEVERITY_WARNING,
            !local.ecg_lead_connected,
            &local
        );

        vTaskDelay(pdMS_TO_TICKS(ALERT_CHECK_INTERVAL_MS));
    }
}
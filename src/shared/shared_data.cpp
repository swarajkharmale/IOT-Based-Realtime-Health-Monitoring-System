#include "shared_data.h"
#include <string.h>

SemaphoreHandle_t g_health_mutex         = NULL;
SemaphoreHandle_t g_i2c_mutex            = NULL;
QueueHandle_t     g_ecg_queue            = NULL;

TaskHandle_t      g_max30102_task_handle = NULL;
TaskHandle_t      g_display_task_handle  = NULL;
TaskHandle_t      g_ecg_task_handle      = NULL;
TaskHandle_t      g_ds18b20_task_handle  = NULL;
QueueHandle_t g_alert_queue        = NULL;
TaskHandle_t  g_alert_task_handle  = NULL;
TaskHandle_t  g_sim800l_task_handle = NULL;

HealthData_t g_health;

void shared_data_init(void) {
    memset(&g_health, 0, sizeof(HealthData_t));

    g_health.heart_rate         = 0.0f;
    g_health.spo2               = 0.0f;
    g_health.finger_detected    = false;
    g_health.hr_valid           = false;
    g_health.spo2_valid         = false;
    g_health.signal_strength    = 0;
    g_health.ecg_sample         = 0;
    g_health.ecg_lead_connected = false;
    g_health.ecg_valid          = false;
    g_health.ecg_r_peak_time    = 0;
    g_health.temperature        = 0.0f;
    g_health.temp_valid         = false;
    g_health.systolic_bp        = 0.0f;
    g_health.diastolic_bp       = 0.0f;
    g_health.bp_valid           = false;
    g_health.ptt_ms             = 0.0f;
    g_health.time_valid         = false;
    g_health.uptime_seconds     = 0;
    g_health.sim800l_ready = false;
    g_health.ppg_pulse_time  = 0;
    g_health.ppg_pulse_valid = false;

    memset(g_health.timestamp, 0, sizeof(g_health.timestamp));
    strncpy(g_health.timestamp, "--:--:--", sizeof(g_health.timestamp) - 1);

    g_health_mutex = xSemaphoreCreateMutex();
    g_i2c_mutex    = xSemaphoreCreateMutex();
    g_ecg_queue    = xQueueCreate(256, sizeof(int16_t));
    // Add inside shared_data_init(), alongside g_ecg_queue creation
    g_alert_queue = xQueueCreate(10, sizeof(Alert_t));
    configASSERT(g_alert_queue != NULL);

    configASSERT(g_health_mutex != NULL);
    configASSERT(g_i2c_mutex    != NULL);
    configASSERT(g_ecg_queue    != NULL);

    Serial.println("[SHARED] Init OK");
}

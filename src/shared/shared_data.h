// src/shared/shared_data.h
#pragma once

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"

typedef struct {
    // ── MAX30102 ──────────────────────────────────────
    float    heart_rate;
    float    spo2;
    bool     finger_detected;
    bool     hr_valid;
    bool     spo2_valid;
    uint8_t  signal_strength;

    // ── ECG ───────────────────────────────────────────
    int16_t  ecg_sample;            // latest raw ADC sample
    bool     ecg_lead_connected;    // LO+ LO- status
    bool     ecg_valid;             // lead on + signal good
    uint32_t ecg_r_peak_time;       // millis() of last R-peak
                                    // used for PTT calculation

    // ── DS18B20 ───────────────────────────────────────
    float    temperature;
    bool     temp_valid;

    // ── Blood Pressure (PTT method) ───────────────────
    float    systolic_bp;           // mmHg — placeholder
    float    diastolic_bp;          // mmHg — placeholder
    bool     bp_valid;              // false until calibrated
    float    ptt_ms;                // pulse transit time ms

    // ── RTC (placeholder for now) ─────────────────────
    char     timestamp[20];         // "HH:MM:SS"
    bool     time_valid;

    // Adding these two fields to HealthData_t struct
    bool     wifi_connected;        // WiFi status
    bool     mqtt_connected;        // MQTT broker status
    // Adding these fields to HealthData_t struct
    bool     sim800l_ready;         // SIM800L modem registered on network

    // ── MAX30102 PPG pulse timing (for PTT) ───────────────
    uint32_t ppg_pulse_time;        // millis() of last PPG pulse peak
    bool     ppg_pulse_valid;       // fresh pulse detected this cycle

    // ── System ────────────────────────────────────────
    uint32_t uptime_seconds;
} HealthData_t;

// ── Shared handles ────────────────────────────────────
extern SemaphoreHandle_t g_health_mutex;
extern SemaphoreHandle_t g_i2c_mutex;
extern HealthData_t      g_health;
extern QueueHandle_t     g_ecg_queue;   // ECG samples → display

// ── Task handles ──────────────────────────────────────
extern TaskHandle_t g_max30102_task_handle;
extern TaskHandle_t g_display_task_handle;
extern TaskHandle_t g_ecg_task_handle;
extern TaskHandle_t g_ds18b20_task_handle;

// Add to existing extern declarations
extern TaskHandle_t g_rtc_task_handle;
extern TaskHandle_t g_mqtt_task_handle;

// Add to existing extern declarations
extern QueueHandle_t g_alert_queue;
extern TaskHandle_t  g_alert_task_handle;
extern TaskHandle_t  g_sim800l_task_handle;
extern TaskHandle_t g_bp_task_handle;


// sim800l
// ── Alert types ────────────────────────────────────────
typedef enum {
    ALERT_TYPE_SPO2_LOW    = 0,
    ALERT_TYPE_HR_HIGH     = 1,
    ALERT_TYPE_HR_LOW      = 2,
    ALERT_TYPE_TEMP_HIGH   = 3,
    ALERT_TYPE_TEMP_CRITICAL = 4,
    ALERT_TYPE_ECG_LEAD_OFF  = 5,
    ALERT_TYPE_COUNT
} AlertType_t;

typedef enum {
    ALERT_SEVERITY_INFO     = 1,
    ALERT_SEVERITY_WARNING  = 2,
    ALERT_SEVERITY_CRITICAL = 3
} AlertSeverity_t;

typedef struct {
    AlertType_t     type;
    AlertSeverity_t severity;
    bool            resolved;     // true = "back to normal" message
    char            message[100];
} Alert_t;


void shared_data_init(void);
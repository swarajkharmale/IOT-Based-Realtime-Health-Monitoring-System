// include/config.h
#pragma once

// ── I2C ──────────────────────────────────────────────
#define I2C_SDA_PIN             21
#define I2C_SCL_PIN             22

// ── ECG AD8232 ────────────────────────────────────────
#define ECG_ADC_PIN             35
#define ECG_LO_PLUS_PIN         26
#define ECG_LO_MINUS_PIN        27
#define ECG_SAMPLE_RATE_HZ      250
#define ECG_SAMPLE_MS           (1000 / ECG_SAMPLE_RATE_HZ)

// ── DS18B20 ───────────────────────────────────────────
#define ONE_WIRE_PIN            4
#define TEMP_READ_MS            5000

// ── MAX30102 ──────────────────────────────────────────
#define HR_VALID_MIN            40.0f
#define HR_VALID_MAX            180.0f
#define SPO2_VALID_MIN          80.0f

// ── Display ───────────────────────────────────────────
#define DISPLAY_REFRESH_MS      100
#define SCREEN_ROTATE_MS        4000

// ── Blood Pressure ────────────────────────────────────
#define BP_CALIBRATED           false
#define BP_PTT_ALPHA            0.9f
#define BP_SYS_OFFSET           120.0f
#define BP_DIA_OFFSET           80.0f

// ── WiFi ──────────────────────────────────────────────
#define WIFI_SSID               "motorola"
#define WIFI_PASSWORD           "87654321"
#define WIFI_TIMEOUT_MS         15000
#define WIFI_RETRY_DELAY_MS     5000

// ── MQTT ──────────────────────────────────────────────

#define MQTT_BROKER_IP          "10.76.72.132" //your broker ip
#define MQTT_BROKER_PORT        1883
#define MQTT_CLIENT_ID          "esp32_health_monitor"
#define MQTT_USERNAME           ""      // leave empty if no auth
#define MQTT_PASSWORD           ""      // leave empty if no auth
#define MQTT_RECONNECT_MS       5000

// MQTT Topics
#define MQTT_TOPIC_VITALS       "health/vitals"
#define MQTT_TOPIC_ECG          "health/ecg"
#define MQTT_TOPIC_STATUS       "health/status"

// Publish intervals
#define MQTT_VITALS_MS          1000    // vitals every 1 second
#define MQTT_ECG_BATCH          25      // publish 25 ECG samples at once
#define MQTT_STATUS_MS          10000   // status every 10 seconds

#define RTC_UPDATE_MS   1000    // update timestamp every 1s

// ── NTP Time Sync ──────────────────────────────────────
#define NTP_SERVER1         "pool.ntp.org"
#define NTP_SERVER2         "time.google.com"
#define GMT_OFFSET_SEC      19800    // India = UTC+5:30 = 5.5*3600
#define DAYLIGHT_OFFSET_SEC 0        // India has no DST
#define NTP_SYNC_TIMEOUT_MS 10000


// ── SIM800L ───────────────────────────────────────────
#define SIM800L_TX_PIN       17     // ESP32 TX → SIM800L RX
#define SIM800L_RX_PIN       16     // ESP32 RX ← SIM800L TX
#define SIM800L_BAUD         9600
#define SIM800L_UART_NUM     2

// Phone number to receive alerts — include country code
#define ALERT_PHONE_NUMBER   "+919999999999"  // replace with your phone number

// ── Alert Thresholds ──────────────────────────────────
#define ALERT_SPO2_CRITICAL_LOW    85.0f
#define ALERT_HR_CRITICAL_HIGH     120.0f
#define ALERT_HR_CRITICAL_LOW      40.0f
#define ALERT_TEMP_WARNING_HIGH    38.5f
#define ALERT_TEMP_CRITICAL_HIGH   40.0f

// ── Alert Task Settings ───────────────────────────────
#define ALERT_CHECK_INTERVAL_MS    2000     // check every 2s
#define ALERT_SMS_COOLDOWN_MS      60000    // 60s between same alert SMS
#define ALERT_RESOLVED_COOLDOWN_MS 30000    // 30s before "resolved" SMS

// ── Blood Pressure PTT Constants ──────────────────────
// Population average constants — NOT personally calibrated
// Replace A,C with YOUR values after cuff calibration session
// Model: BP = A + B × ln(PTT_ms)
#define BP_PTT_CALIBRATED        false   // flip to true after calibration

#define BP_SYS_CONST_A           163.0f  // population average
#define BP_SYS_CONST_B           -29.0f  // population average
#define BP_DIA_CONST_A           87.0f   // population average
#define BP_DIA_CONST_B           -15.0f  // population average

// Smoothing — average over last N PTT measurements
// reduces noise from single-beat jitter
#define BP_PTT_SMOOTH_COUNT      5

// Valid physiological range
#define PTT_MIN_MS               80
#define PTT_MAX_MS               400

// Window after ECG R-peak to look for PPG pulse
#define PTT_SEARCH_WINDOW_MS     400
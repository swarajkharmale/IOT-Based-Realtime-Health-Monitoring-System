// src/display/oled_display.cpp
#include "oled_display.h"
#include "../shared/shared_data.h"

// U8G2 — SSD1306 128x64 I2C OLED
// Change constructor if your OLED is different
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C
    u8g2(U8G2_R0, U8X8_PIN_NONE);

// ── Init ──────────────────────────────────────────────
bool oled_init(void) {
    if (xSemaphoreTake(g_i2c_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        Serial.println("[OLED] Could not take I2C mutex");
        return false;
    }

    bool ok = u8g2.begin();
    u8g2.setContrast(200);
    xSemaphoreGive(g_i2c_mutex);

    if (!ok) {
        Serial.println("[OLED] Init FAILED");
        return false;
    }

    Serial.println("[OLED] Initialized OK");
    oled_show_startup();
    return true;
}

// ── Startup screen ────────────────────────────────────
void oled_show_startup(void) {
    if (xSemaphoreTake(g_i2c_mutex, pdMS_TO_TICKS(100)) != pdTRUE)
        return;

    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(10, 25, "Health Monitor");
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(25, 45, "Initializing...");
    u8g2.sendBuffer();

    xSemaphoreGive(g_i2c_mutex);
    vTaskDelay(pdMS_TO_TICKS(2000));
}

// ── No finger screen ──────────────────────────────────
void oled_show_no_finger(void) {
    if (xSemaphoreTake(g_i2c_mutex, pdMS_TO_TICKS(50)) != pdTRUE)
        return;

    u8g2.clearBuffer();

    // Title bar
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 10, "Health Monitor");
    u8g2.drawHLine(0, 13, 128);

    // Message
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(15, 38, "Place Finger");

    // Finger icon using rectangles
    u8g2.drawRFrame(54, 45, 20, 14, 3);
    u8g2.drawRFrame(56, 42, 6,  6,  2);
    u8g2.drawRFrame(64, 42, 6,  6,  2);

    u8g2.sendBuffer();
    xSemaphoreGive(g_i2c_mutex);
}

// ── Measuring progress screen ─────────────────────────
void oled_show_measuring(uint8_t progress) {
    // progress 0-100
    if (xSemaphoreTake(g_i2c_mutex, pdMS_TO_TICKS(50)) != pdTRUE)
        return;

    u8g2.clearBuffer();

    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 10, "Health Monitor");
    u8g2.drawHLine(0, 13, 128);

    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(20, 35, "Measuring...");

    // Progress bar
    u8g2.drawFrame(10, 45, 108, 12);
    uint8_t fill = (uint8_t)((progress / 100.0f) * 104);
    if (fill > 0)
        u8g2.drawBox(12, 47, fill, 8);

    // Percentage
    char pct[8];
    snprintf(pct, sizeof(pct), "%d%%", progress);
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(56, 63, pct);

    u8g2.sendBuffer();
    xSemaphoreGive(g_i2c_mutex);
}

// ── Main vitals screen ────────────────────────────────
void oled_show_vitals(HealthData_t *data) {
    if (xSemaphoreTake(g_i2c_mutex, pdMS_TO_TICKS(50)) != pdTRUE)
        return;

    char hr_str[16];
    char spo2_str[16];
    char sig_str[16];

    // Format values
    if (data->hr_valid)
        snprintf(hr_str,   sizeof(hr_str),   "%.0f", data->heart_rate);
    else
        snprintf(hr_str,   sizeof(hr_str),   "--");

    if (data->spo2_valid)
        snprintf(spo2_str, sizeof(spo2_str), "%.1f%%", data->spo2);
    else
        snprintf(spo2_str, sizeof(spo2_str), "--.-%%" );

    snprintf(sig_str, sizeof(sig_str),
        "Sig:%d%%", data->signal_strength);

    u8g2.clearBuffer();

    // ── Title bar ─────────────────────────────────────
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 10, "Health Monitor");
    u8g2.drawHLine(0, 13, 128);

    // ── Heart Rate ────────────────────────────────────
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 28, "HR:");

    u8g2.setFont(u8g2_font_ncenB14_tr);  // large font
    u8g2.drawStr(25, 30, hr_str);

    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(85, 28, "BPM");

    // ── Divider ───────────────────────────────────────
    u8g2.drawHLine(0, 35, 128);

    // ── SpO2 ──────────────────────────────────────────
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 48, "SpO2:");

    u8g2.setFont(u8g2_font_ncenB14_tr);
    u8g2.drawStr(38, 50, spo2_str);

    // ── Signal strength ───────────────────────────────
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 63, sig_str);

    // ── Validity indicators ───────────────────────────
    if (!data->hr_valid)
        u8g2.drawStr(90, 63, "HR?");
    if (!data->spo2_valid)
        u8g2.drawStr(108, 63, "O2?");

    u8g2.sendBuffer();
    xSemaphoreGive(g_i2c_mutex);
}

// ── Screen 1: Health Vitals ───────────────────────────
void oled_show_health_screen(HealthData_t *data) {
    if (xSemaphoreTake(g_i2c_mutex,
                       pdMS_TO_TICKS(50)) != pdTRUE) return;

    char hr_str[10];
    char spo2_str[10];
    char temp_str[10];

    if (data->hr_valid)
        snprintf(hr_str, sizeof(hr_str), "%.0f", data->heart_rate);
    else
        snprintf(hr_str, sizeof(hr_str), "--");

    if (data->spo2_valid)
        snprintf(spo2_str, sizeof(spo2_str), "%.1f%%", data->spo2);
    else
        snprintf(spo2_str, sizeof(spo2_str), "--");

    if (data->temp_valid)
        snprintf(temp_str, sizeof(temp_str), "%.1fC", data->temperature);
    else
        snprintf(temp_str, sizeof(temp_str), "--");

    u8g2.clearBuffer();

    // ── Title ──────────────────────────────────────────
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 10, "Health Monitor");
    u8g2.drawHLine(0, 12, 128);

    // ── HR ─────────────────────────────────────────────
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 25, "HR:");
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(22, 25, hr_str);
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(75, 25, "BPM");

    // ── SpO2 ───────────────────────────────────────────
    u8g2.drawStr(0, 38, "SpO2:");
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(36, 38, spo2_str);

    // ── Temp ───────────────────────────────────────────
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 51, "Temp:");
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(36, 51, temp_str);

    // ── Bottom line: single overall status summary ─────
    u8g2.setFont(u8g2_font_6x10_tr);
    bool all_ok = data->finger_detected &&
                  data->ecg_lead_connected &&
                  data->temp_valid;

    if (all_ok)
        u8g2.drawStr(0, 63, "Status: All Sensors OK");
    else
        u8g2.drawStr(0, 63, "Status: Check Sensors");

    u8g2.sendBuffer();
    xSemaphoreGive(g_i2c_mutex);
}

// ── Screen 2: System & Connectivity ───────────────────
void oled_show_ecg_screen(HealthData_t *data) {
    if (xSemaphoreTake(g_i2c_mutex,
                       pdMS_TO_TICKS(50)) != pdTRUE) return;

    u8g2.clearBuffer();

    // ── Title ──────────────────────────────────────────
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(0, 10, "System Status");
    u8g2.drawHLine(0, 12, 128);

    // ── Row 1: ECG + Time ────────────────────────────────
    u8g2.drawStr(0, 23, "ECG:");
    u8g2.drawStr(28, 23,
        data->ecg_lead_connected ? "OK" : "OFF");

    u8g2.drawStr(60, 23, "Time:");
    u8g2.drawStr(94, 23, data->timestamp);

    // ── Row 2: WiFi + MQTT ───────────────────────────────
    u8g2.drawStr(0, 36, "WiFi:");
    u8g2.drawStr(30, 36,
        data->wifi_connected ? "OK" : "X");

    u8g2.drawStr(60, 36, "MQTT:");
    u8g2.drawStr(94, 36,
        data->mqtt_connected ? "OK" : "X");

    // ── Row 3: SIM800L + BP ──────────────────────────────
    u8g2.drawStr(0, 49, "GSM:");
    u8g2.drawStr(28, 49,
        data->sim800l_ready ? "OK" : "X");


    // In oled_show_ecg_screen(), replace BP line:
    u8g2.drawStr(60, 49, "BP:");
    if (data->bp_valid) {
        char bp_str[12];
        snprintf(bp_str, sizeof(bp_str),
            "%.0f/%.0f",
            data->systolic_bp,
            data->diastolic_bp);
        u8g2.drawStr(82, 49, bp_str);
    } else {
        u8g2.drawStr(82, 49, "N/A");
    }
    // u8g2.drawStr(60, 49, "BP:");
    // if (data->bp_valid)
    //     u8g2.drawStr(82, 49, "--/--");  // until PTT calibrated
    // else
    //     u8g2.drawStr(82, 49, "N/A");

    // ── Row 4: Signal quality ────────────────────────────
    u8g2.setFont(u8g2_font_6x10_tr);
    char sig_str[24];
    snprintf(sig_str, sizeof(sig_str),
        "Signal: %d%%", data->signal_strength);
    u8g2.drawStr(0, 62, sig_str);

    u8g2.sendBuffer();
    xSemaphoreGive(g_i2c_mutex);
}












// // ── Screen 1: Health Monitor ──────────────────────────
// void oled_show_health_screen(HealthData_t *data) {
//     if (xSemaphoreTake(g_i2c_mutex,
//                        pdMS_TO_TICKS(50)) != pdTRUE) return;

//     char hr_str[10];
//     char spo2_str[10];
//     char temp_str[10];

//     // Format values
//     if (data->hr_valid)
//         snprintf(hr_str,   sizeof(hr_str),   "%.0f", data->heart_rate);
//     else
//         snprintf(hr_str,   sizeof(hr_str),   "--");

//     if (data->spo2_valid)
//         snprintf(spo2_str, sizeof(spo2_str), "%.1f%%", data->spo2);
//     else
//         snprintf(spo2_str, sizeof(spo2_str), "--");

//     if (data->temp_valid)
//         snprintf(temp_str, sizeof(temp_str), "%.1fC", data->temperature);
//     else
//         snprintf(temp_str, sizeof(temp_str), "--");

//     u8g2.clearBuffer();

//     // Title
//     u8g2.setFont(u8g2_font_6x10_tr);
//     u8g2.drawStr(0, 10, "Health Monitor");
//     u8g2.drawHLine(0, 12, 128);

//     // HR
//     u8g2.setFont(u8g2_font_6x10_tr);
//     u8g2.drawStr(0, 25, "HR:");
//     u8g2.setFont(u8g2_font_ncenB10_tr);
//     u8g2.drawStr(22, 25, hr_str);
//     u8g2.setFont(u8g2_font_6x10_tr);
//     u8g2.drawStr(75, 25, "BPM");

//     // SpO2
//     u8g2.drawStr(0, 38, "SpO2:");
//     u8g2.setFont(u8g2_font_ncenB10_tr);
//     u8g2.drawStr(36, 38, spo2_str);

//     // Temp
//     u8g2.setFont(u8g2_font_6x10_tr);
//     u8g2.drawStr(0, 51, "Temp:");
//     u8g2.setFont(u8g2_font_ncenB10_tr);
//     u8g2.drawStr(36, 51, temp_str);

//     // ECG status bottom
//     u8g2.setFont(u8g2_font_6x10_tr);
//     if (data->ecg_lead_connected)
//         u8g2.drawStr(0, 63, "ECG: Connected  [OK]");
//     else
//         u8g2.drawStr(0, 63, "ECG: Lead Off   [!]");

//     u8g2.sendBuffer();
//     xSemaphoreGive(g_i2c_mutex);
// }

// // ── Screen 2: ECG Monitor ─────────────────────────────
// void oled_show_ecg_screen(HealthData_t *data) {
//     if (xSemaphoreTake(g_i2c_mutex,
//                        pdMS_TO_TICKS(50)) != pdTRUE) return;

//     u8g2.clearBuffer();

//     // Title
//     u8g2.setFont(u8g2_font_6x10_tr);
//     u8g2.drawStr(0, 10, "ECG Monitor");
//     u8g2.drawHLine(0, 12, 128);

//     // Lead status
//     u8g2.drawStr(0, 25, "Lead:");
//     if (data->ecg_lead_connected) {
//         u8g2.drawStr(36, 25, "Connected");
//     } else {
//         u8g2.drawStr(36, 25, "DISCONNECTED");
//     }

//     // Signal quality
//     u8g2.drawStr(0, 38, "Signal:");
//     if (data->ecg_lead_connected) {
//         if (data->signal_strength > 60)
//             u8g2.drawStr(46, 38, "Good");
//         else if (data->signal_strength > 30)
//             u8g2.drawStr(46, 38, "Fair");
//         else
//             u8g2.drawStr(46, 38, "Weak");
//     } else {
//         u8g2.drawStr(46, 38, "--");
//     }

//     // Time placeholder — DS3231 not implemented yet
//     u8g2.drawStr(0, 51, "Time:");
//     if (data->time_valid)
//         u8g2.drawStr(36, 51, data->timestamp);
//     else
//         u8g2.drawStr(36, 51, "--:--:--");

//     // In oled_show_ecg_screen() add at bottom:
// u8g2.setFont(u8g2_font_6x10_tr);

// // WiFi status
// u8g2.drawStr(0, 63, "WiFi:");
// if (data->wifi_connected)
//     u8g2.drawStr(30, 63, "OK");
// else
//     u8g2.drawStr(30, 63, "X");

// // MQTT status
// u8g2.drawStr(55, 63, "MQTT:");
// if (data->mqtt_connected)
//     u8g2.drawStr(90, 63, "OK");
// else
//     u8g2.drawStr(90, 63, "X");
//         // BP placeholder
//     u8g2.drawStr(0, 63, "BP: -- / -- mmHg");

//     u8g2.sendBuffer();
//     xSemaphoreGive(g_i2c_mutex);
// }
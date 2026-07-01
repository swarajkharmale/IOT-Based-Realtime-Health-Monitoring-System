// src/sensors/ecg_sensor.cpp
#include "ecg_sensor.h"
#include "config.h"

// ADC calibration
static esp_adc_cal_characteristics_t adc_chars;
static bool adc_calibrated = false;

// ── R-peak detection state ────────────────────────────
static int16_t  ecg_prev        = 0;
static int16_t  ecg_prev2       = 0;
static int16_t  ecg_threshold   = 2048;   // dynamic threshold
static int16_t  ecg_peak        = 0;
static int16_t  ecg_trough      = 4095;
static uint32_t last_r_peak_ms  = 0;
static bool     was_rising      = false;

// ── Init ──────────────────────────────────────────────
bool ecg_init(void) {
    // LO+ LO- as digital inputs
    pinMode(ECG_LO_PLUS_PIN,  INPUT);
    pinMode(ECG_LO_MINUS_PIN, INPUT);

    // ADC1 CH7 = GPIO35
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(
        ADC1_CHANNEL_7,
        ADC_ATTEN_DB_11     // 0-3.3V range
    );

    // Apply factory calibration
    esp_adc_cal_value_t cal_type =
        esp_adc_cal_characterize(
            ADC_UNIT_1,
            ADC_ATTEN_DB_11,
            ADC_WIDTH_BIT_12,
            1100,
            &adc_chars
        );

    adc_calibrated = true;

    if (cal_type == ESP_ADC_CAL_VAL_EFUSE_TP) {
        Serial.println("[ECG] ADC cal: Two Point");
    } else if (cal_type == ESP_ADC_CAL_VAL_EFUSE_VREF) {
        Serial.println("[ECG] ADC cal: eFuse Vref");
    } else {
        Serial.println("[ECG] ADC cal: Default Vref");
    }

    Serial.println("[ECG] Init OK");
    return true;
}

// ── Lead detection ────────────────────────────────────
bool ecg_leads_connected(void) {
    // LO+ or LO- HIGH means lead is OFF patient
    bool lo_plus  = digitalRead(ECG_LO_PLUS_PIN);
    bool lo_minus = digitalRead(ECG_LO_MINUS_PIN);
    return (!lo_plus && !lo_minus);
}

// ── Simple R-peak detector ────────────────────────────
static bool detect_r_peak(int16_t sample) {
    bool r_peak = false;

    // Update dynamic threshold
    // Slowly track midpoint between peak and trough
    ecg_threshold = (int16_t)(
        ecg_threshold * 0.99f +
        ((ecg_peak + ecg_trough) / 2) * 0.01f
    );

    // Detect rising → falling transition above threshold
    bool above_threshold = (sample > ecg_threshold);
    bool falling = (sample < ecg_prev) && (ecg_prev >= ecg_prev2);
    bool was_above = (ecg_prev > ecg_threshold);

    if (falling && was_above && above_threshold) {
        uint32_t now = millis();
        // Minimum 300ms between beats (max 200 BPM)
        if ((now - last_r_peak_ms) > 300) {
            r_peak          = true;
            last_r_peak_ms  = now;
            ecg_peak        = ecg_prev; // prev was the peak
        }
    }

    // Track trough
    if (sample < ecg_trough) ecg_trough = sample;

    // Decay trough slowly upward
    ecg_trough = (int16_t)(ecg_trough * 0.999f + 0 * 0.001f);

    // Decay peak slowly downward
    if (!r_peak)
        ecg_peak = (int16_t)(ecg_peak * 0.999f);

    ecg_prev2 = ecg_prev;
    ecg_prev  = sample;

    return r_peak;
}

// ── Read one sample ───────────────────────────────────
ECG_Sample_t ecg_read_sample(void) {
    ECG_Sample_t result = {0};

    result.lead_connected = ecg_leads_connected();

    if (result.lead_connected) {
        // Oversample x4 for noise reduction
        uint32_t sum = 0;
        for (int i = 0; i < 4; i++) {
            sum += adc1_get_raw(ADC1_CHANNEL_7);
        }
        result.sample = (int16_t)(sum / 4);

        // R-peak detection
        result.r_peak_detected = detect_r_peak(result.sample);
        if (result.r_peak_detected) {
            result.r_peak_time_ms = last_r_peak_ms;
        }
    } else {
        result.sample          = 0;
        result.r_peak_detected = false;
    }

    return result;
}
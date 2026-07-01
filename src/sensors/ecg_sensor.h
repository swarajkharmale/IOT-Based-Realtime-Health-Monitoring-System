// src/sensors/ecg_sensor.h
#pragma once

#include <Arduino.h>
#include "driver/adc.h"
#include "esp_adc_cal.h"

typedef struct {
    int16_t  sample;            // raw ADC value
    bool     lead_connected;    // true = leads on patient
    bool     r_peak_detected;   // true = R peak found this sample
    uint32_t r_peak_time_ms;    // millis() of R peak
} ECG_Sample_t;

bool       ecg_init(void);
ECG_Sample_t ecg_read_sample(void);
bool       ecg_leads_connected(void);
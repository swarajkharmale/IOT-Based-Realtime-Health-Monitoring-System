// src/sensors/max30102_sensor.h
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <MAX30105.h>
#include <heartRate.h>
#include <spo2_algorithm.h>

// Result struct returned after each calculation
typedef struct {
    float   heart_rate;
    float   spo2;
    bool    hr_valid;
    bool    spo2_valid;
    bool    finger_detected;
    uint8_t signal_strength;    // derived from IR value
    // Add to MAX30102_Result_t struct
    uint32_t pulse_time_ms;     // millis() when pulse peak detected
    bool     pulse_time_valid;  // true if a beat was detected this cycle
} MAX30102_Result_t;

bool            max30102_init(void);
MAX30102_Result_t max30102_read_and_calculate(void);
bool            max30102_finger_present(void);
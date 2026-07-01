#include "max30102_sensor.h"
#include "../shared/shared_data.h"
#include "config.h"

static MAX30105 sensor;

// Beat detection variables
#define RATE_SIZE 4             // average over 4 readings
static byte    rates[RATE_SIZE];
static byte    rate_spot  = 0;
static long    last_beat  = 0;
static float   beats_per_minute = 0;
static float   beat_avg   = 0;

// SpO2 buffers
static uint32_t ir_buffer[100];
static uint32_t red_buffer[100];
static uint32_t last_pulse_time_ms = 0;
static bool     pulse_detected     = false;

// ── Init ──────────────────────────────────────────────
bool max30102_init(void) {
    if (xSemaphoreTake(g_i2c_mutex,
                       pdMS_TO_TICKS(1000)) != pdTRUE) {
        Serial.println("[MAX30102] I2C mutex timeout");
        return false;
    }

    bool found = sensor.begin(Wire, I2C_SPEED_FAST);

    if (!found) {
        xSemaphoreGive(g_i2c_mutex);
        Serial.println("[MAX30102] Not found!");
        return false;
    }

    sensor.setup(
        60,     // LED brightness
        4,      // sample average
        2,      // LED mode (2 = Red + IR for SpO2)
        400,    // sample rate
        411,    // pulse width
        4096    // ADC range
    );

    xSemaphoreGive(g_i2c_mutex);
    Serial.println("[MAX30102] Init OK");
    return true;
}

// ── Finger detection ──────────────────────────────────
bool max30102_finger_present(void) {
    if (xSemaphoreTake(g_i2c_mutex,
                       pdMS_TO_TICKS(50)) != pdTRUE)
        return false;

    uint32_t ir = sensor.getIR();
    xSemaphoreGive(g_i2c_mutex);

    return (ir > 50000);
}

// ── Signal strength ───────────────────────────────────
static uint8_t calculate_signal_strength(uint32_t ir_val) {
    if (ir_val < 50000)  return 0;
    if (ir_val > 200000) return 100;
    return (uint8_t)((ir_val - 50000) / 1500);
}

// ── SpO2 calculation ──────────────────────────────────
// Simple ratio-based SpO2 from red/IR buffers
static float calculate_spo2(uint32_t *red_buf,
                             uint32_t *ir_buf,
                             uint8_t   size) {
    // Find DC component (mean)
    float red_mean = 0, ir_mean = 0;
    for (int i = 0; i < size; i++) {
        red_mean += red_buf[i];
        ir_mean  += ir_buf[i];
    }
    red_mean /= size;
    ir_mean  /= size;

    // Find AC component (RMS of AC signal)
    float red_rms = 0, ir_rms = 0;
    for (int i = 0; i < size; i++) {
        float red_ac = red_buf[i] - red_mean;
        float ir_ac  = ir_buf[i]  - ir_mean;
        red_rms += red_ac * red_ac;
        ir_rms  += ir_ac  * ir_ac;
    }
    red_rms = sqrt(red_rms / size);
    ir_rms  = sqrt(ir_rms  / size);

    if (ir_rms  == 0) return 0;
    if (ir_mean == 0) return 0;

    // R ratio
    float R = (red_rms / red_mean) / (ir_rms / ir_mean);

    // Empirical SpO2 formula
    float spo2 = 110.0f - 25.0f * R;

    // Clamp to valid range
    if (spo2 > 100.0f) spo2 = 100.0f;
    if (spo2 < 80.0f)  spo2 = 0.0f;   // invalid

    return spo2;
}

// ── Main read + calculate ─────────────────────────────
MAX30102_Result_t max30102_read_and_calculate(void) {
    MAX30102_Result_t result = {0};

    // Collect 100 samples for SpO2
    for (uint8_t i = 0; i < 100; i++) {
        bool    sample_ready = false;
        uint8_t timeout      = 0;

        // Poll until sample available
        while (!sample_ready && timeout < 100) {
            if (xSemaphoreTake(g_i2c_mutex,
                               pdMS_TO_TICKS(50)) == pdTRUE) {
                sensor.check();
                sample_ready = sensor.available();
                xSemaphoreGive(g_i2c_mutex);
            }
            if (!sample_ready) {
                vTaskDelay(pdMS_TO_TICKS(1));
                timeout++;
            }
        }

        if (!sample_ready) continue;

        if (xSemaphoreTake(g_i2c_mutex,
                           pdMS_TO_TICKS(50)) == pdTRUE) {
            red_buffer[i] = sensor.getRed();
            ir_buffer[i]  = sensor.getIR();
            sensor.nextSample();
            xSemaphoreGive(g_i2c_mutex);
        }

        // ── Beat detection using SparkFun heartRate.h ─
        long ir_val = ir_buffer[i];


        // Inside the for loop in max30102_read_and_calculate()
        // Replace existing checkForBeat block with this:

        if (checkForBeat(ir_buffer[i])) {
            long delta       = millis() - last_beat;
            last_beat        = millis();
            beats_per_minute = 60.0f / (delta / 1000.0f);

            // ── Record exact pulse timestamp for PTT ──────
            // This is the moment the pulse PEAK was detected
            // at the finger — the END point of PTT measurement
            last_pulse_time_ms = millis();
            pulse_detected     = true;

            if (beats_per_minute > HR_VALID_MIN &&
                beats_per_minute < HR_VALID_MAX) {
                rates[rate_spot++] = (byte)beats_per_minute;
                rate_spot %= RATE_SIZE;

                beat_avg = 0;
                for (byte x = 0; x < RATE_SIZE; x++)
                    beat_avg += rates[x];
                beat_avg /= RATE_SIZE;
            }
        }

        // if (checkForBeat(ir_val) == true) {
        //     long delta  = millis() - last_beat;
        //     last_beat   = millis();

        //     beats_per_minute = 60.0f / (delta / 1000.0f);

        //     // Only store valid BPM range
        //     if (beats_per_minute > HR_VALID_MIN &&
        //         beats_per_minute < HR_VALID_MAX) {

        //         rates[rate_spot++] = (byte)beats_per_minute;
        //         rate_spot %= RATE_SIZE;

        //         // Average last RATE_SIZE readings
        //         beat_avg = 0;
        //         for (byte x = 0; x < RATE_SIZE; x++)
        //             beat_avg += rates[x];
        //         beat_avg /= RATE_SIZE;
        //     }
        // }

        vTaskDelay(pdMS_TO_TICKS(10));
    }

    // ── Compile results ───────────────────────────────
    result.finger_detected = (ir_buffer[99] > 50000);

    if (result.finger_detected) {
        // Heart rate from beat detection
        if (beat_avg >= HR_VALID_MIN &&
            beat_avg <= HR_VALID_MAX) {
            result.heart_rate = beat_avg;
            result.hr_valid   = true;
        }

        // SpO2 from buffer calculation
        float spo2 = calculate_spo2(red_buffer, ir_buffer, 100);
        if (spo2 >= SPO2_VALID_MIN && spo2 <= 100.0f) {
            result.spo2       = spo2;
            result.spo2_valid = true;
        }

        result.signal_strength =
            calculate_signal_strength(ir_buffer[50]);
    }

    // Debug
    Serial.printf("[MAX30102] BPM:%.1f Avg:%.1f "
                  "SpO2:%.1f Sig:%d\n",
        beats_per_minute, beat_avg,
        result.spo2, result.signal_strength);

        // ── Add pulse timestamp to result ─────────────────
    result.pulse_time_ms   = last_pulse_time_ms;
    result.pulse_time_valid = pulse_detected;

    // Reset for next call
    pulse_detected = false;
    return result;
}
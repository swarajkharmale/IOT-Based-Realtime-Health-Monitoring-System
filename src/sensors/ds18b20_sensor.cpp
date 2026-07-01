// src/sensors/ds18b20_sensor.cpp
#include "ds18b20_sensor.h"
#include "config.h"

static OneWire         one_wire(ONE_WIRE_PIN);
static DallasTemperature ds18b20(&one_wire);

// ── Init ──────────────────────────────────────────────
bool ds18b20_init(void) {
    ds18b20.begin();

    uint8_t device_count = ds18b20.getDeviceCount();
    if (device_count == 0) {
        Serial.println("[DS18B20] No sensor found!");
        return false;
    }

    // 12-bit resolution = 0.0625°C accuracy
    ds18b20.setResolution(12);
    ds18b20.setWaitForConversion(false); // non-blocking

    Serial.printf("[DS18B20] Found %d sensor(s)\n",
                  device_count);
    return true;
}

// ── Validity check ────────────────────────────────────
bool ds18b20_is_valid(float temp) {
    // DS18B20 returns 85.0 on error
    // and -127.0 when not connected
    return (temp != DEVICE_DISCONNECTED_C &&
            temp != 85.0f                 &&
            temp  > 10.0f                 &&
            temp  < 50.0f);
}

// ── Read temperature ──────────────────────────────────
float ds18b20_read_temp(void) {
    // Request conversion
    ds18b20.requestTemperatures();

    // Wait for 12-bit conversion (750ms)
    // Using vTaskDelay so other tasks run freely
    vTaskDelay(pdMS_TO_TICKS(750));

    float temp = ds18b20.getTempCByIndex(0);

    if (!ds18b20_is_valid(temp)) {
        Serial.printf("[DS18B20] Invalid reading: %.2f\n", temp);
        return -999.0f;
    }

    Serial.printf("[DS18B20] Temp: %.2f C\n", temp);
    return temp;
}
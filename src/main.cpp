#include <Arduino.h>
#include <Wire.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "shared/shared_data.h"
#include "tasks/task_max30102.h"
#include "tasks/task_display.h"
#include "tasks/task_ecg.h"
#include "tasks/task_ds18b20.h"
#include "tasks/task_rtc.h"
#include "tasks/task_mqtt.h"
#include "tasks/task_sim800l.h"
#include "tasks/task_alert.h"
#include "tasks/task_bp.h"
#include "config.h"

TaskHandle_t g_rtc_task_handle  = NULL;
TaskHandle_t g_mqtt_task_handle = NULL;  
TaskHandle_t g_bp_task_handle = NULL;
// TaskHandle_t g_alert_task_handle = NULL;
// TaskHandle_t g_sim800l_task_handle = NULL;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n[MAIN] Health Monitor Starting...");

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.setClock(400000);
    Serial.println("[MAIN] I2C OK");

    shared_data_init();

    // Core 1 — sensor tasks
    xTaskCreatePinnedToCore(ECG_Task,      "ECG",   2048,
                            NULL, 24, &g_ecg_task_handle,      1);

    xTaskCreatePinnedToCore(MAX30102_Task, "SPO2",  4096,
                            NULL, 12, &g_max30102_task_handle,  1);

    xTaskCreatePinnedToCore(DS18B20_Task,  "TEMP",  2048,
                            NULL, 10, &g_ds18b20_task_handle,   1);

    xTaskCreatePinnedToCore(RTC_Task,      "RTC",   2048,
                            NULL,  9, &g_rtc_task_handle,       1);

    xTaskCreatePinnedToCore(BP_Task, "BP", 3072,
                            NULL, 8, &g_bp_task_handle,         1);

    xTaskCreatePinnedToCore(Display_Task,  "OLED",  4096,
                            NULL,  7, &g_display_task_handle,   1);

       // Core 0 — communication tasks
    xTaskCreatePinnedToCore(MQTT_Task,     "MQTT",   8192,
                            NULL,  6, &g_mqtt_task_handle,      0);

    xTaskCreatePinnedToCore(Alert_Task,    "ALERT",  3072,
                            NULL, 15, &g_alert_task_handle,     0);

    xTaskCreatePinnedToCore(SIM800L_Task,  "SIM800L", 4096,
                            NULL,  5, &g_sim800l_task_handle,   0);

    Serial.println("[MAIN] All tasks launched");
}

void loop() {
    vTaskDelete(NULL);
}
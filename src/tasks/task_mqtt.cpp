// src/tasks/task_mqtt.cpp
#include "task_mqtt.h"
#include "../comms/wifi_manager.h"
#include "../comms/mqtt_manager.h"
#include "../shared/shared_data.h"
#include "config.h"
#include "../sensors/ds3231_rtc.h"

// ── Track if we've synced NTP already ─────────────────
static bool ntp_synced = false;

// ── Connection state ──────────────────────────────────
static ConnectionState_t conn_state = CONN_STATE_DISCONNECTED;

// ── Update OLED connection status in g_health ─────────
static void update_conn_status(ConnectionState_t state) {
    conn_state = state;

    // Store WiFi + MQTT status in shared data
    // Display task reads this to show on OLED
    if (xSemaphoreTake(g_health_mutex,
                       pdMS_TO_TICKS(20)) == pdTRUE) {
        switch (state) {
            case CONN_STATE_DISCONNECTED:
            case CONN_STATE_WIFI_CONNECTING:
                g_health.wifi_connected = false;
                g_health.mqtt_connected = false;
                break;
            case CONN_STATE_WIFI_CONNECTED:
            case CONN_STATE_MQTT_CONNECTING:
                g_health.wifi_connected = true;
                g_health.mqtt_connected = false;
                break;
            case CONN_STATE_MQTT_CONNECTED:
                g_health.wifi_connected = true;
                g_health.mqtt_connected = true;
                break;
            case CONN_STATE_ERROR:
                g_health.wifi_connected = false;
                g_health.mqtt_connected = false;
                break;
        }
        xSemaphoreGive(g_health_mutex);
    }
}

// ── Clear stale ECG queue on reconnect ────────────────
static void flush_ecg_queue(void) {
    int16_t dummy;
    uint16_t flushed = 0;
    while (xQueueReceive(g_ecg_queue, &dummy, 0) == pdTRUE) {
        flushed++;
    }
    if (flushed > 0) {
        Serial.printf("[MQTT] Flushed %d stale ECG samples\n",
                      flushed);
    }
}

// ── WiFi connection with timeout ──────────────────────
static bool connect_wifi(void) {
    update_conn_status(CONN_STATE_WIFI_CONNECTING);
    Serial.printf("[MQTT] WiFi connecting to %s\n", WIFI_SSID);

    bool ok = wifi_init();

    if (ok) {
        update_conn_status(CONN_STATE_WIFI_CONNECTED);
        Serial.printf("[MQTT] WiFi OK — IP: %s\n",
                      wifi_local_ip().c_str());
        
        // Sync RTC with NTP server if not set
        if (!ntp_synced) {
            if (rtc_sync_with_ntp()) {
                ntp_synced = true;
            }
            // If sync fails, we'll just keep using
            // whatever time DS3231 already has
            // (compile-time fallback from earlier)
        }
    } else {
        update_conn_status(CONN_STATE_DISCONNECTED);
        Serial.println("[MQTT] WiFi FAILED");
    }
    return ok;
}

// ── MQTT connection with timeout ──────────────────────
static bool connect_mqtt(void) {
    update_conn_status(CONN_STATE_MQTT_CONNECTING);
    Serial.println("[MQTT] Connecting to broker...");

    bool ok = mqtt_reconnect();

    if (ok) {
        update_conn_status(CONN_STATE_MQTT_CONNECTED);
        Serial.println("[MQTT] Broker connected");
        flush_ecg_queue();  // discard stale ECG data
    } else {
        update_conn_status(CONN_STATE_WIFI_CONNECTED);
        Serial.println("[MQTT] Broker FAILED");
    }
    return ok;
}

// ── Payload builders ──────────────────────────────────
static void build_vitals_payload(char *buf,
                                  uint16_t size,
                                  HealthData_t *d) {

    // In task_mqtt.cpp, update build_vitals_payload():
    snprintf(buf, size,
        "{"
        "\"hr\":%.1f,"
        "\"hr_valid\":%s,"
        "\"spo2\":%.1f,"
        "\"spo2_valid\":%s,"
        "\"temp\":%.2f,"
        "\"temp_valid\":%s,"
        "\"ecg_lead\":%s,"
        "\"signal\":%d,"
        "\"ptt\":%.0f,"
        "\"sys_bp\":%.0f,"
        "\"dia_bp\":%.0f,"
        "\"bp_valid\":%s,"
        "\"ts\":\"%s\""
        "}",
        d->heart_rate,
        d->hr_valid          ? "true" : "false",
        d->spo2,
        d->spo2_valid        ? "true" : "false",
        d->temperature,
        d->temp_valid        ? "true" : "false",
        d->ecg_lead_connected ? "true" : "false",
        d->signal_strength,
        d->ptt_ms,
        d->systolic_bp,
        d->diastolic_bp,
        d->bp_valid          ? "true" : "false",
        d->timestamp
    );                                
    // snprintf(buf, size,
    //     "{"
    //     "\"hr\":%.1f,"
    //     "\"hr_valid\":%s,"
    //     "\"spo2\":%.1f,"
    //     "\"spo2_valid\":%s,"
    //     "\"temp\":%.2f,"
    //     "\"temp_valid\":%s,"
    //     "\"ecg_lead\":%s,"
    //     "\"signal\":%d,"
    //     "\"ts\":\"%s\""
    //     "}",
    //     d->heart_rate,
    //     d->hr_valid          ? "true" : "false",
    //     d->spo2,
    //     d->spo2_valid        ? "true" : "false",
    //     d->temperature,
    //     d->temp_valid        ? "true" : "false",
    //     d->ecg_lead_connected ? "true" : "false",
    //     d->signal_strength,
    //     d->timestamp
    // );
}

static void build_ecg_payload(char *buf,
                               uint16_t size,
                               int16_t *samples,
                               uint8_t count) {
    uint16_t pos = 0;
    pos += snprintf(buf + pos, size - pos,
                    "{\"ecg\":[");
    for (uint8_t i = 0; i < count; i++) {
        if (pos >= size - 10) break;
        pos += snprintf(buf + pos, size - pos,
            i < count - 1 ? "%d," : "%d]}",
            samples[i]);
    }
}

static void build_status_payload(char *buf,
                                  uint16_t size) {
    snprintf(buf, size,
        "{"
        "\"status\":\"online\","
        "\"ip\":\"%s\","
        "\"rssi\":%d,"
        "\"uptime\":%lu,"
        "\"free_heap\":%lu"
        "}",
        wifi_local_ip().c_str(),
        wifi_rssi(),
        (unsigned long)(millis() / 1000),
        (unsigned long)ESP.getFreeHeap()
    );
}

// ── MQTT Task ─────────────────────────────────────────
void MQTT_Task(void *pvParam) {
    Serial.println("[TASK_MQTT] Started");

     // ── Configure server address ONLY ─────────────────
    // Safe to call before WiFi connects — does NOT
    // touch the network, just sets values on client object
    mqtt_configure_server();

    char        vitals_buf[256];
    char        ecg_buf[256];
    char        status_buf[200];
    int16_t     ecg_batch[MQTT_ECG_BATCH];
    uint8_t     ecg_idx         = 0;
    HealthData_t local;

    TickType_t  vitals_timer    = xTaskGetTickCount();
    TickType_t  status_timer    = xTaskGetTickCount();
    TickType_t  reconnect_timer = xTaskGetTickCount();

    while (1) {

        // ── State machine ─────────────────────────────
        switch (conn_state) {

            // ── Not connected → try WiFi ──────────────
            case CONN_STATE_DISCONNECTED:
            case CONN_STATE_ERROR:
                // Throttle reconnect attempts
                if ((xTaskGetTickCount() - reconnect_timer)
                     >= pdMS_TO_TICKS(WIFI_RETRY_DELAY_MS)) {
                    reconnect_timer = xTaskGetTickCount();
                    connect_wifi();
                }
                break;

            // ── WiFi OK → try MQTT ────────────────────
            case CONN_STATE_WIFI_CONNECTED:
            case CONN_STATE_MQTT_CONNECTING:
                if ((xTaskGetTickCount() - reconnect_timer)
                     >= pdMS_TO_TICKS(MQTT_RECONNECT_MS)) {
                    reconnect_timer = xTaskGetTickCount();
                    connect_mqtt();
                }
                break;

            // ── Fully connected → publish data ────────
            case CONN_STATE_MQTT_CONNECTED:

                // Check WiFi still alive
                if (!wifi_is_connected()) {
                    Serial.println("[MQTT] WiFi lost!");
                    update_conn_status(CONN_STATE_DISCONNECTED);
                    reconnect_timer = xTaskGetTickCount();
                    break;
                }

                // Check MQTT still alive
                if (!mqtt_is_connected()) {
                    Serial.println("[MQTT] Broker lost!");
                    update_conn_status(CONN_STATE_WIFI_CONNECTED);
                    reconnect_timer = xTaskGetTickCount();
                    break;
                }

                // Keep MQTT alive
                mqtt_loop();

                // Publish vitals every 1 second
                if ((xTaskGetTickCount() - vitals_timer)
                     >= pdMS_TO_TICKS(MQTT_VITALS_MS)) {
                    vitals_timer = xTaskGetTickCount();

                    if (xSemaphoreTake(g_health_mutex,
                                       pdMS_TO_TICKS(50))
                                       == pdTRUE) {
                        local = g_health;
                        xSemaphoreGive(g_health_mutex);
                    }

                    build_vitals_payload(vitals_buf,
                                         sizeof(vitals_buf),
                                         &local);
                    mqtt_publish(MQTT_TOPIC_VITALS,
                                 vitals_buf);

                    Serial.printf("[MQTT] %s\n", vitals_buf);
                }

                // Drain ECG queue → batch publish
                int16_t sample;
                while (xQueueReceive(g_ecg_queue,
                                     &sample, 0) == pdTRUE) {
                    ecg_batch[ecg_idx++] = sample;
                    if (ecg_idx >= MQTT_ECG_BATCH) {
                        ecg_idx = 0;
                        build_ecg_payload(ecg_buf,
                                          sizeof(ecg_buf),
                                          ecg_batch,
                                          MQTT_ECG_BATCH);
                        mqtt_publish(MQTT_TOPIC_ECG,
                                     ecg_buf);
                    }
                }

                // Publish status every 10 seconds
                if ((xTaskGetTickCount() - status_timer)
                     >= pdMS_TO_TICKS(MQTT_STATUS_MS)) {
                    status_timer = xTaskGetTickCount();
                    build_status_payload(status_buf,
                                         sizeof(status_buf));
                    mqtt_publish(MQTT_TOPIC_STATUS,
                                 status_buf, true);
                }
                break;

            default:
                update_conn_status(CONN_STATE_DISCONNECTED);
                break;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
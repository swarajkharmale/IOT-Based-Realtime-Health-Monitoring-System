// src/comms/wifi_manager.cpp
#include "wifi_manager.h"
#include "config.h"

// ── Init and connect ──────────────────────────────────
bool wifi_init(void) {
    Serial.printf("[WiFi] Connecting to %s\n", WIFI_SSID);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    uint32_t start = millis();

    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_TIMEOUT_MS) {
            Serial.println("[WiFi] Connection TIMEOUT");
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(500));
        Serial.print(".");
    }

    Serial.println();
    Serial.printf("[WiFi] Connected. IP: %s  RSSI: %d dBm\n",
        WiFi.localIP().toString().c_str(),
        WiFi.RSSI());

    return true;
}

// ── Status checks ─────────────────────────────────────
bool wifi_is_connected(void) {
    return (WiFi.status() == WL_CONNECTED);
}

String wifi_local_ip(void) {
    return WiFi.localIP().toString();
}

int8_t wifi_rssi(void) {
    return (int8_t)WiFi.RSSI();
}

// ── Reconnect if dropped ──────────────────────────────
void wifi_reconnect_if_needed(void) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WiFi] Disconnected — reconnecting...");
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED) {
            if (millis() - start > WIFI_TIMEOUT_MS) {
                Serial.println("[WiFi] Reconnect failed");
                return;
            }
            vTaskDelay(pdMS_TO_TICKS(500));
        }
        Serial.printf("[WiFi] Reconnected. IP: %s\n",
            WiFi.localIP().toString().c_str());
    }
}
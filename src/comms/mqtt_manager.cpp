// src/comms/mqtt_manager.cpp
#include "mqtt_manager.h"
#include "config.h"

static WiFiClient   wifi_client;
static PubSubClient mqtt_client(wifi_client);

// ── Configure server address only — safe to call anytime ──
// Does NOT attempt connection — just sets IP/port on client object
bool mqtt_configure_server(void) {
    mqtt_client.setServer(MQTT_BROKER_IP, MQTT_BROKER_PORT);
    mqtt_client.setBufferSize(512);

    Serial.printf("[MQTT] Broker configured: %s:%d\n",
        MQTT_BROKER_IP, MQTT_BROKER_PORT);

    return true;
}


// ── Init ──────────────────────────────────────────────
bool mqtt_init(void) {
    mqtt_client.setServer(MQTT_BROKER_IP, MQTT_BROKER_PORT);

    // Increase buffer for ECG JSON payload
    mqtt_client.setBufferSize(512);

    Serial.printf("[MQTT] Broker: %s:%d\n",
        MQTT_BROKER_IP, MQTT_BROKER_PORT);

    return mqtt_reconnect();
}

// ── Status ────────────────────────────────────────────
bool mqtt_is_connected(void) {
    return mqtt_client.connected();
}

// ── Reconnect ─────────────────────────────────────────
bool mqtt_reconnect(void) {
    if (mqtt_client.connected()) return true;

    Serial.print("[MQTT] Connecting...");

    bool connected = false;

    // With or without credentials
    if (strlen(MQTT_USERNAME) > 0) {
        connected = mqtt_client.connect(
            MQTT_CLIENT_ID,
            MQTT_USERNAME,
            MQTT_PASSWORD
        );
    } else {
        connected = mqtt_client.connect(MQTT_CLIENT_ID);
    }

    if (connected) {
        Serial.println(" Connected!");

        // Publish online status
        mqtt_client.publish(
            MQTT_TOPIC_STATUS,
            "{\"status\":\"online\"}",
            true    // retain = true so broker remembers
        );
        return true;
    }

    Serial.printf(" Failed. RC=%d\n",
        mqtt_client.state());
    return false;
}

// ── Publish ───────────────────────────────────────────
bool mqtt_publish(const char *topic,
                  const char *payload,
                  bool retain) {
    if (!mqtt_client.connected()) return false;

    bool ok = mqtt_client.publish(topic, payload, retain);
    if (!ok) {
        Serial.printf("[MQTT] Publish failed: %s\n", topic);
    }
    return ok;
}

// ── Must call regularly to keep connection alive ───────
void mqtt_loop(void) {
    mqtt_client.loop();
}
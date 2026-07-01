// src/comms/mqtt_manager.h
#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>

// Connection states
typedef enum {
    CONN_STATE_DISCONNECTED  = 0,
    CONN_STATE_WIFI_CONNECTING,
    CONN_STATE_WIFI_CONNECTED,
    CONN_STATE_MQTT_CONNECTING,
    CONN_STATE_MQTT_CONNECTED,
    CONN_STATE_ERROR
} ConnectionState_t;

bool mqtt_configure_server(void);   
bool mqtt_init(void);              
bool mqtt_is_connected(void);
bool mqtt_reconnect(void);
bool mqtt_publish(const char *topic, const char *payload, bool retain = false);
void mqtt_loop(void);
ConnectionState_t mqtt_get_state(void);


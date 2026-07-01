// src/comms/wifi_manager.h
#pragma once

#include <Arduino.h>
#include <WiFi.h>

bool wifi_init(void);
bool wifi_is_connected(void);
void wifi_reconnect_if_needed(void);
String wifi_local_ip(void);
int8_t wifi_rssi(void);
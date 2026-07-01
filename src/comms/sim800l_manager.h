// src/comms/sim800l_manager.h
#pragma once

#include <Arduino.h>

bool sim800l_init(void);
bool sim800l_send_sms(const char *phone_number, const char *message);
bool sim800l_is_ready(void);
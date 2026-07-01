// src/comms/sim800l_manager.cpp
#define TINY_GSM_MODEM_SIM800
#include <TinyGsmClient.h>
#include "sim800l_manager.h"
#include "../shared/shared_data.h"
#include "config.h"

static HardwareSerial sim_serial(SIM800L_UART_NUM);
static TinyGsm         modem(sim_serial);
static bool            modem_ready = false;

// ── Init ──────────────────────────────────────────────
bool sim800l_init(void) {
    Serial.println("[SIM800L] Initializing UART...");

    sim_serial.begin(SIM800L_BAUD, SERIAL_8N1,
                     SIM800L_RX_PIN, SIM800L_TX_PIN);

    vTaskDelay(pdMS_TO_TICKS(3000));  // SIM800L boot time

    Serial.println("[SIM800L] Restarting modem...");
    if (!modem.restart()) {
        Serial.println("[SIM800L] Restart failed, trying init...");
        if (!modem.init()) {
            Serial.println("[SIM800L] Modem init FAILED");
            modem_ready = false;
            return false;
        }
    }

    String modemInfo = modem.getModemInfo();
    Serial.printf("[SIM800L] Modem: %s\n", modemInfo.c_str());

    // Wait for network registration
    Serial.println("[SIM800L] Waiting for network...");
    if (!modem.waitForNetwork(30000)) {
        Serial.println("[SIM800L] Network registration FAILED");
        modem_ready = false;
        return false;
    }

    Serial.println("[SIM800L] Network registered");

    if (modem.isNetworkConnected()) {
        Serial.println("[SIM800L] Network connected OK");
    }

    int signalQuality = modem.getSignalQuality();
    Serial.printf("[SIM800L] Signal quality: %d\n", signalQuality);

    modem_ready = true;
    Serial.println("[SIM800L] Init OK — ready for SMS");
    return true;
}

// ── Status ────────────────────────────────────────────
bool sim800l_is_ready(void) {
    return modem_ready;
}

// ── Send SMS ──────────────────────────────────────────
bool sim800l_send_sms(const char *phone_number,
                      const char *message) {
    if (!modem_ready) {
        Serial.println("[SIM800L] Not ready — cannot send SMS");
        return false;
    }

    Serial.printf("[SIM800L] Sending SMS to %s: %s\n",
                  phone_number, message);

    bool sent = modem.sendSMS(String(phone_number),
                              String(message));

    if (sent) {
        Serial.println("[SIM800L] SMS sent successfully");
    } else {
        Serial.println("[SIM800L] SMS send FAILED");
    }

    return sent;
}
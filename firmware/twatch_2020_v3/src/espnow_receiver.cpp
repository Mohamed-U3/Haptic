/**
 * @file espnow_receiver.cpp
 * @brief Implementation of ESP-NOW alert receiver on LILYGO T-Watch-2020 V3.
 */

#include "espnow_receiver.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <string.h>

namespace haptic {

volatile bool EspNowReceiver::has_new_packet_ = false;
WatchAlertPacket EspNowReceiver::latest_packet_{};

void EspNowReceiver::onDataRecv(const uint8_t* /*mac_addr*/, const uint8_t* data, int data_len) {
    if (!data || data_len != static_cast<int>(sizeof(WatchAlertPacket))) {
        return;
    }

    WatchAlertPacket incoming{};
    memcpy(&incoming, data, sizeof(WatchAlertPacket));
    if (incoming.version != kProtocolVersion) {
        return;
    }

    memcpy(&latest_packet_, &incoming, sizeof(WatchAlertPacket));
    has_new_packet_ = true;
}

bool EspNowReceiver::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    Serial.printf("[T-Watch] Wi-Fi STA MAC (use in ESP32-S3 config.h): %s\n",
                  WiFi.macAddress().c_str());

    if (esp_now_init() != ESP_OK) {
        Serial.println("[ESP-NOW] ERROR: esp_now_init() failed");
        return false;
    }

    esp_now_register_recv_cb(onDataRecv);
    Serial.println("[ESP-NOW] Receiver ready.");
    return true;
}

bool EspNowReceiver::takeLatestAlert(WatchAlertPacket& out_pkt) {
    if (!has_new_packet_) {
        return false;
    }
    noInterrupts();
    memcpy(&out_pkt, &latest_packet_, sizeof(WatchAlertPacket));
    has_new_packet_ = false;
    interrupts();
    return true;
}

}  // namespace haptic

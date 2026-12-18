/**
 * @file espnow_link.cpp
 * @brief Implementation of ESP-NOW transmitter from ESP32-S3 hub to T-Watch.
 */

#include "espnow_link.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <string.h>

namespace haptic {

volatile uint32_t EspNowLink::tx_success_count_ = 0;
volatile uint32_t EspNowLink::tx_fail_count_ = 0;

void EspNowLink::onDataSent(const uint8_t* /*mac_addr*/, int status) {
    if (status == ESP_NOW_SEND_SUCCESS) {
        tx_success_count_ = tx_success_count_ + 1;
    } else {
        tx_fail_count_ = tx_fail_count_ + 1;
    }
}

bool EspNowLink::begin(const uint8_t peer_mac[6]) {
    memcpy(peer_mac_, peer_mac, sizeof(peer_mac_));

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    if (esp_now_init() != ESP_OK) {
        Serial.println("[ESP-NOW] ERROR: esp_now_init() failed");
        ready_ = false;
        return false;
    }

    esp_now_register_send_cb(
        reinterpret_cast<esp_now_send_cb_t>(&EspNowLink::onDataSent));

    esp_now_peer_info_t peer_info{};
    memcpy(peer_info.peer_addr, peer_mac_, 6);
    peer_info.channel = 0;
    peer_info.encrypt = false;

    if (esp_now_add_peer(&peer_info) != ESP_OK) {
        Serial.println("[ESP-NOW] ERROR: Failed to add T-Watch peer");
        ready_ = false;
        return false;
    }

    ready_ = true;
    Serial.printf("[ESP-NOW] Ready. Local STA MAC: %s\n", WiFi.macAddress().c_str());
    return true;
}

bool EspNowLink::sendAlert(const WatchAlertPacket& pkt) {
    if (!ready_) {
        return false;
    }
    const esp_err_t res = esp_now_send(
        peer_mac_, reinterpret_cast<const uint8_t*>(&pkt), sizeof(WatchAlertPacket));
    return (res == ESP_OK);
}

}  // namespace haptic

/**
 * @file espnow_link.h
 * @brief ESP-NOW wireless transmitter from ESP32-S3 hub to LILYGO T-Watch-2020 V3.
 */

#ifndef HAPTIC_ESPNOW_LINK_H
#define HAPTIC_ESPNOW_LINK_H

#include <stdint.h>

#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Sends prioritized WatchAlertPacket frames over ESP-NOW.
 */
class EspNowLink {
public:
    /**
     * @brief Initializes Wi-Fi STA mode, ESP-NOW stack, and registers the T-Watch peer.
     * @param peer_mac 6-byte MAC address of the T-Watch (or broadcast FF:FF:FF:FF:FF:FF).
     * @return true if initialization and peer registration succeeded.
     */
    bool begin(const uint8_t peer_mac[6]);

    /**
     * @brief Transmits a WatchAlertPacket to the registered T-Watch peer.
     * @param pkt Alert packet to send.
     * @return true if esp_now_send() accepted the packet.
     */
    bool sendAlert(const WatchAlertPacket& pkt);

    /** @brief Returns true if ESP-NOW is initialized and ready. */
    bool isReady() const { return ready_; }

    /** @brief Total number of packets successfully acknowledged at the link layer. */
    uint32_t txSuccessCount() const { return tx_success_count_; }

    /** @brief Total number of packets that failed link-layer delivery. */
    uint32_t txFailCount() const { return tx_fail_count_; }

private:
    static void onDataSent(const uint8_t* mac_addr, int status);

    uint8_t peer_mac_[6] = {};
    bool ready_ = false;
    static volatile uint32_t tx_success_count_;
    static volatile uint32_t tx_fail_count_;
};

}  // namespace haptic

#endif  // HAPTIC_ESPNOW_LINK_H

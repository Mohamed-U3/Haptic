/**
 * @file espnow_receiver.h
 * @brief ESP-NOW wireless receiver for WatchAlertPacket messages on the T-Watch-2020 V3.
 */

#ifndef HAPTIC_TWATCH_ESPNOW_RECEIVER_H
#define HAPTIC_TWATCH_ESPNOW_RECEIVER_H

#include <stdint.h>

#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Receives WatchAlertPacket frames sent by the ESP32-S3 headset hub over ESP-NOW.
 */
class EspNowReceiver {
public:
    /**
     * @brief Initializes Wi-Fi STA mode and registers the ESP-NOW receive callback.
     * @return true if initialization succeeded.
     */
    bool begin();

    /**
     * @brief Checks whether a new alert packet arrived since the last call and retrieves it.
     * @param out_pkt Destination packet struct.
     * @return true if a new packet was copied into out_pkt.
     */
    bool takeLatestAlert(WatchAlertPacket& out_pkt);

private:
    static void onDataRecv(const uint8_t* mac_addr, const uint8_t* data, int data_len);

    static volatile bool has_new_packet_;
    static WatchAlertPacket latest_packet_;
};

}  // namespace haptic

#endif  // HAPTIC_TWATCH_ESPNOW_RECEIVER_H

/**
 * @file s3_uart_link.h
 * @brief Framed UART transmitter from ESP32-CAM to ESP32-S3 hub.
 */

#ifndef HAPTIC_S3_UART_LINK_H
#define HAPTIC_S3_UART_LINK_H

#include <HardwareSerial.h>

#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Encodes and transmits CamDetectionPacket frames over UART to the ESP32-S3.
 */
class S3UartLink {
public:
    explicit S3UartLink(HardwareSerial& serial = Serial2);

    /** @brief Initializes the UART peripheral. */
    void begin();

    /**
     * @brief Sends a framed CamDetectionPacket with CRC-8.
     * @param pkt Detection packet to transmit.
     * @return true if the frame was encoded and written.
     */
    bool sendDetection(const CamDetectionPacket& pkt);

private:
    HardwareSerial& serial_;
};

}  // namespace haptic

#endif  // HAPTIC_S3_UART_LINK_H

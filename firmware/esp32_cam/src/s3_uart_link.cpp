/**
 * @file s3_uart_link.cpp
 * @brief Implementation of framed UART transmitter from ESP32-CAM to ESP32-S3 hub.
 */

#include "s3_uart_link.h"

#include <Arduino.h>

#include "config.h"
#include "haptic_framing.h"

namespace haptic {

S3UartLink::S3UartLink(HardwareSerial& serial) : serial_(serial) {}

void S3UartLink::begin() {
    serial_.begin(cam_config::kS3UartBaud, SERIAL_8N1,
                  cam_config::kS3UartRxPin, cam_config::kS3UartTxPin);
    Serial.printf("[S3-UART] Ready on TX=%d RX=%d @ %lu bps\n",
                  cam_config::kS3UartTxPin, cam_config::kS3UartRxPin,
                  static_cast<unsigned long>(cam_config::kS3UartBaud));
}

bool S3UartLink::sendDetection(const CamDetectionPacket& pkt) {
    uint8_t frame[sizeof(CamDetectionPacket) + kFrameOverhead];
    const size_t len = encodeFrame(reinterpret_cast<const uint8_t*>(&pkt),
                                   sizeof(CamDetectionPacket), frame, sizeof(frame));
    if (len == 0) {
        return false;
    }
    return serial_.write(frame, len) == len;
}

}  // namespace haptic

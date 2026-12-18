/**
 * @file cam_uart_link.cpp
 * @brief Implementation of non-blocking framed UART reception from ESP32-CAM.
 */

#include "cam_uart_link.h"

#include <Arduino.h>
#include <string.h>

#include "config.h"
#include "pins.h"

namespace haptic {

CamUartLink::CamUartLink(HardwareSerial& serial) : serial_(serial) {}

void CamUartLink::begin() {
    decoder_.reset();
    serial_.begin(config::kCamUartBaud, SERIAL_8N1, pins::kCamUartRx, pins::kCamUartTx);
    Serial.printf("[CAM-UART] Listening on RX=%d TX=%d @ %lu bps\n",
                  pins::kCamUartRx, pins::kCamUartTx,
                  static_cast<unsigned long>(config::kCamUartBaud));
}

bool CamUartLink::poll(CamDetectionPacket& out_pkt) {
    while (serial_.available() > 0) {
        const int raw = serial_.read();
        if (raw < 0) {
            break;
        }
        if (decoder_.feed(static_cast<uint8_t>(raw))) {
            if (decoder_.payloadLength() == sizeof(CamDetectionPacket)) {
                memcpy(&out_pkt, decoder_.payload(), sizeof(CamDetectionPacket));
                if (out_pkt.version == kProtocolVersion) {
                    return true;
                }
            }
        }
    }
    return false;
}

}  // namespace haptic

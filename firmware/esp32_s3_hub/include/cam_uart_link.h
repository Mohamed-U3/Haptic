/**
 * @file cam_uart_link.h
 * @brief Non-blocking UART receiver for framed CamDetectionPacket messages from ESP32-CAM.
 */

#ifndef HAPTIC_CAM_UART_LINK_H
#define HAPTIC_CAM_UART_LINK_H

#include <HardwareSerial.h>

#include "haptic_framing.h"
#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Receives framed object-detection packets from the ESP32-CAM over UART1.
 */
class CamUartLink {
public:
    /**
     * @brief Constructs the UART link bound to a HardwareSerial port (default Serial1).
     * @param serial Reference to HardwareSerial instance.
     */
    explicit CamUartLink(HardwareSerial& serial = Serial1);

    /**
     * @brief Configures UART pins and baud rate.
     */
    void begin();

    /**
     * @brief Drains available UART bytes without blocking.
     * @param out_pkt Populated if a complete, valid CamDetectionPacket was received.
     * @return true if a new packet was decoded and stored in out_pkt.
     */
    bool poll(CamDetectionPacket& out_pkt);

private:
    HardwareSerial& serial_;
    FrameDecoder decoder_;
};

}  // namespace haptic

#endif  // HAPTIC_CAM_UART_LINK_H

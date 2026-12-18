/**
 * @file haptic_hub.h
 * @brief Top-level coordinator for the ESP32-S3 headset hub.
 */

#ifndef HAPTIC_HUB_H
#define HAPTIC_HUB_H

#include <stdint.h>

#include "cam_uart_link.h"
#include "espnow_link.h"
#include "fall_detector.h"
#include "haptic_protocol.h"
#include "tof_array.h"

namespace haptic {

/**
 * @brief Orchestrates ToF polling, MPU6050 fall detection, ESP32-CAM UART reception,
 *        and prioritized ESP-NOW alerting to the LILYGO T-Watch-2020 V3.
 */
class HapticHub {
public:
    /**
     * @brief Initializes I2C, all sensors, UART link, and ESP-NOW link.
     */
    void begin();

    /**
     * @brief Non-blocking main loop tick. Call repeatedly from Arduino loop().
     */
    void tick();

private:
    static void scanI2cBus(const char* stage_label);
    void emitTelemetry();
    void pollSerialCommands();

    void dispatchAlert(AlertType type, uint8_t priority, DirectionZone dir,
                       ProximityZone prox, ObjectClass obj, uint8_t conf_pct,
                       FallState fall_state);

    static DirectionZone camXToDirection(uint8_t bbox_center_x);

    TofArray tof_;
    FallDetector fall_detector_;
    CamUartLink cam_link_;
    EspNowLink espnow_;

    uint32_t last_tof_poll_ms_ = 0;
    uint32_t last_imu_poll_ms_ = 0;
    uint32_t last_prox_alert_ms_ = 0;
    uint32_t last_heartbeat_ms_ = 0;
    uint32_t last_telem_ms_ = 0;
    FallState last_fall_state_ = FallState::kNormal;
    ObjectClass last_cam_obj_ = ObjectClass::kUnknown;
    uint8_t last_cam_conf_ = 0;
    DirectionZone last_cam_dir_ = DirectionZone::kCenter;
    char cmd_buf_[48] = {};
    uint8_t cmd_len_ = 0;
    uint16_t seq_num_ = 0;
};

}  // namespace haptic

#endif  // HAPTIC_HUB_H

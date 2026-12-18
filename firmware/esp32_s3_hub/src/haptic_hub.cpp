/**
 * @file haptic_hub.cpp
 * @brief Top-level coordinator implementation for the ESP32-S3 headset hub.
 */

#include "haptic_hub.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"
#include "pins.h"

namespace haptic {

void HapticHub::begin() {
    Serial.println("\n=== Haptic ESP32-S3 Headset Hub Boot ===");

    Wire.begin(pins::kI2cSda, pins::kI2cScl, config::kI2cClockHz);
    Serial.printf("[I2C] Bus initialized (SDA=%d, SCL=%d, %lu Hz)\n",
                  pins::kI2cSda, pins::kI2cScl,
                  static_cast<unsigned long>(config::kI2cClockHz));

    const uint8_t tof_count = tof_.begin();
    Serial.printf("[Hub] VL53L0X sensors online: %u / %u\n", tof_count, kTofSensorCount);

    fall_detector_.begin();
    cam_link_.begin();
    espnow_.begin(config::kTWatchPeerMac);

    const uint32_t now = millis();
    last_tof_poll_ms_ = now;
    last_imu_poll_ms_ = now;
    last_prox_alert_ms_ = now;
    last_heartbeat_ms_ = now;
    Serial.println("[Hub] Ready.");
}

void HapticHub::tick() {
    const uint32_t now = millis();

    // 1. Highest priority: MPU6050 fall/accident detection
    if ((now - last_imu_poll_ms_) >= config::kImuPollIntervalMs) {
        last_imu_poll_ms_ = now;
        const FallState state = fall_detector_.poll(now);
        if (state == FallState::kFallConfirmed && last_fall_state_ != FallState::kFallConfirmed) {
            Serial.println("[ALERT] FALL CONFIRMED! Dispatching emergency alert.");
            dispatchAlert(AlertType::kFallEmergency, 255, DirectionZone::kAll,
                          tof_.getSummary().worst_zone, ObjectClass::kUnknown, 0, state);
        }
        last_fall_state_ = state;
    }

    // 2. Obstacle avoidance: 3x VL53L0X ToF sensors
    if ((now - last_tof_poll_ms_) >= config::kTofPollIntervalMs) {
        last_tof_poll_ms_ = now;
        tof_.poll();

        const ProximitySummary summary = tof_.getSummary();
        if (summary.worst_zone >= ProximityZone::kMedium &&
            (now - last_prox_alert_ms_) >= config::kProximityAlertIntervalMs) {
            last_prox_alert_ms_ = now;
            const uint8_t priority =
                (summary.worst_zone == ProximityZone::kCritical) ? 220 :
                (summary.worst_zone == ProximityZone::kNear)     ? 180 : 120;

            Serial.printf("[ToF] Obstacle %s (%u mm, zone=%u)\n",
                          directionToString(summary.nearest_direction),
                          summary.nearest_distance_mm,
                          static_cast<unsigned>(summary.worst_zone));

            dispatchAlert(AlertType::kProximity, priority, summary.nearest_direction,
                          summary.worst_zone, ObjectClass::kObstacle, 100,
                          fall_detector_.state());
        }
    }

    // 3. Object recognition packets from ESP32-CAM over UART
    CamDetectionPacket cam_pkt{};
    if (cam_link_.poll(cam_pkt)) {
        if (cam_pkt.confidence_pct >= config::kMinCamConfidencePct) {
            const DirectionZone dir = camXToDirection(cam_pkt.bbox_center_x);
            Serial.printf("[CAM] Detected %s (%u%%) at %s\n",
                          objectClassToString(cam_pkt.object),
                          cam_pkt.confidence_pct,
                          directionToString(dir));

            dispatchAlert(AlertType::kObjectDetected, 150, dir,
                          tof_.getSummary().worst_zone, cam_pkt.object,
                          cam_pkt.confidence_pct, fall_detector_.state());
        }
    }

    // 4. Periodic heartbeat so T-Watch knows the headset is alive
    if ((now - last_heartbeat_ms_) >= config::kHeartbeatIntervalMs) {
        last_heartbeat_ms_ = now;
        const ProximitySummary summary = tof_.getSummary();
        dispatchAlert(AlertType::kHeartbeat, 10, summary.nearest_direction,
                      summary.worst_zone, ObjectClass::kUnknown, 0,
                      fall_detector_.state());
    }
}

void HapticHub::dispatchAlert(AlertType type, uint8_t priority, DirectionZone dir,
                              ProximityZone prox, ObjectClass obj, uint8_t conf_pct,
                              FallState fall_state) {
    WatchAlertPacket pkt{};
    pkt.version = kProtocolVersion;
    pkt.type = type;
    pkt.priority = priority;
    pkt.direction = dir;
    pkt.proximity_zone = prox;
    tof_.getDistances(pkt.distances_mm);
    pkt.object = obj;
    pkt.confidence_pct = conf_pct;
    pkt.fall_state = fall_state;
    pkt.sequence_num = ++seq_num_;

    espnow_.sendAlert(pkt);
}

DirectionZone HapticHub::camXToDirection(uint8_t bbox_center_x) {
    if (bbox_center_x < 85) {
        return DirectionZone::kLeft;
    }
    if (bbox_center_x > 170) {
        return DirectionZone::kRight;
    }
    return DirectionZone::kCenter;
}

}  // namespace haptic

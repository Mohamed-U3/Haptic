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

namespace {
int readI2cReg8(uint8_t addr, uint8_t reg) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) {
        return -1;
    }
    if (Wire.requestFrom(addr, static_cast<uint8_t>(1)) != 1) {
        return -1;
    }
    return Wire.read();
}

int readI2cReg16(uint8_t addr, uint16_t reg) {
    Wire.beginTransmission(addr);
    Wire.write(static_cast<uint8_t>(reg >> 8));
    Wire.write(static_cast<uint8_t>(reg & 0xFF));
    if (Wire.endTransmission(false) != 0) {
        return -1;
    }
    if (Wire.requestFrom(addr, static_cast<uint8_t>(1)) != 1) {
        return -1;
    }
    return Wire.read();
}
}  // namespace

void HapticHub::scanI2cBus(const char* stage_label) {
    Serial.println("------------------------------------------------------------");
    Serial.printf("[I2C-SCAN] Scanning I2C bus (%s)...\n", stage_label);
    Serial.println("[I2C-SCAN] Guide: 0x29 = uninitialized ToF sensor | 0x30/0x31/0x32 = Left/Center/Right ToF");
    Serial.println("[I2C-SCAN]        0x68/0x69 = IMU (MPU6050/MPU6500) for fall detection");

    uint8_t found = 0;
    for (uint8_t addr = 1; addr < 127; ++addr) {
        Wire.beginTransmission(addr);
        const uint8_t err = Wire.endTransmission();
        if (err == 0) {
            const char* role = "Unknown I2C device";
            if (addr == 0x29) {
                role = "VL53L1X ToF at factory default address (will be reassigned via XSHUT)";
            } else if (addr == config::kTofLeftI2cAddr) {
                role = "Left VL53L1X ToF sensor (assigned via GPIO4 XSHUT)";
            } else if (addr == config::kTofCenterI2cAddr) {
                role = "Center VL53L1X ToF sensor (assigned via GPIO5 XSHUT)";
            } else if (addr == config::kTofRightI2cAddr) {
                role = "Right VL53L1X ToF sensor (assigned via GPIO6 XSHUT)";
            } else if (addr == 0x68 || addr == 0x69) {
                role = "IMU accelerometer/gyroscope (used for fall & accident detection)";
            }

            Serial.printf("[I2C-SCAN]   [OK] 0x%02X -> %s\n", addr, role);

            if (addr == 0x29) {
                const int id_l0x = readI2cReg8(0x29, 0xC0);
                const int id_l1x = readI2cReg16(0x29, 0x010F);
                const char* chip = (id_l1x == 0xEA)   ? "VL53L1X (up to 4m)"
                                   : (id_l0x == 0xEE) ? "VL53L0X (up to 2m)"
                                                      : "Other ST ToF";
                Serial.printf("[I2C-SCAN]        Chip ID: %s (reg16 0x010F=0x%02X, reg8 0xC0=0x%02X)\n",
                              chip, id_l1x & 0xFF, id_l0x & 0xFF);
            } else if (addr == 0x68 || addr == 0x69) {
                const int who = readI2cReg8(addr, 0x75);
                const char* model = (who == 0x68)   ? "MPU6050"
                                    : (who == 0x70) ? "MPU6500"
                                    : (who == 0x71) ? "MPU9250"
                                    : (who == 0x98) ? "MPU6050 clone"
                                                    : "Unknown IMU";
                Serial.printf("[I2C-SCAN]        WHO_AM_I (reg 0x75) = 0x%02X -> Detected %s\n",
                              who & 0xFF, model);
            }
            ++found;
        }
    }
    if (found == 0) {
        Serial.println("[I2C-SCAN]   [!] No I2C devices responded. Check SDA=GPIO8, SCL=GPIO9, 3.3V, and GND.");
    } else {
        Serial.printf("[I2C-SCAN] Summary: %u I2C device(s) active on bus.\n", found);
    }
    Serial.println("------------------------------------------------------------");
}

void HapticHub::begin() {
    Serial.println("\n=== Haptic ESP32-S3 Headset Hub Boot ===");

    Wire.begin(pins::kI2cSda, pins::kI2cScl, config::kI2cClockHz);
    Serial.printf("[I2C] Bus initialized (SDA=%d, SCL=%d, %lu Hz)\n",
                  pins::kI2cSda, pins::kI2cScl,
                  static_cast<unsigned long>(config::kI2cClockHz));

    scanI2cBus("before ToF init");

    const uint8_t tof_count = tof_.begin();
    Serial.printf("[Hub] VL53L1X sensors online: %u / %u\n", tof_count, kTofSensorCount);

    scanI2cBus("after ToF init");

    fall_detector_.begin();
    cam_link_.begin();
    espnow_.begin(config::kTWatchPeerMac);

    const uint32_t now = millis();
    last_tof_poll_ms_ = now;
    last_imu_poll_ms_ = now;
    last_prox_alert_ms_ = now;
    last_heartbeat_ms_ = now;
    last_telem_ms_ = now;
    Serial.println("[Hub] Ready. Zone guide: 2=Medium (<=1400mm), 3=Near (<=800mm), 4=Critical (<=400mm).");
    Serial.println("[Hub] Serial commands: SCAN | REINIT_TOF | RESET_FALL | TEST_ALERT");
}

void HapticHub::emitTelemetry() {
    uint16_t dist[kTofSensorCount];
    tof_.getDistances(dist);
    const ProximitySummary summary = tof_.getSummary();
    const ImuSample& imu = fall_detector_.lastSample();

    Serial.printf(
        "TELEM:{\"tof\":[%u,%u,%u],\"tof_ok\":[%u,%u,%u],\"zone\":%u,\"dir\":\"%s\","
        "\"imu_ok\":%u,\"imu_id\":%u,\"ax\":%.2f,\"ay\":%.2f,\"az\":%.2f,"
        "\"gx\":%.2f,\"gy\":%.2f,\"gz\":%.2f,\"fall\":%u,"
        "\"cam_obj\":\"%s\",\"cam_conf\":%u,\"cam_dir\":\"%s\","
        "\"espnow_ok\":%lu,\"espnow_fail\":%lu}\n",
        dist[0], dist[1], dist[2],
        tof_.isOnline(0) ? 1U : 0U, tof_.isOnline(1) ? 1U : 0U, tof_.isOnline(2) ? 1U : 0U,
        static_cast<unsigned>(summary.worst_zone),
        directionToString(summary.nearest_direction),
        fall_detector_.isOnline() ? 1U : 0U,
        static_cast<unsigned>(fall_detector_.whoAmI()),
        imu.accel_x_g, imu.accel_y_g, imu.accel_z_g,
        imu.gyro_x_rads, imu.gyro_y_rads, imu.gyro_z_rads,
        static_cast<unsigned>(fall_detector_.state()),
        objectClassToString(last_cam_obj_),
        static_cast<unsigned>(last_cam_conf_),
        directionToString(last_cam_dir_),
        static_cast<unsigned long>(espnow_.txSuccessCount()),
        static_cast<unsigned long>(espnow_.txFailCount()));
}

void HapticHub::pollSerialCommands() {
    while (Serial.available() > 0) {
        const char c = static_cast<char>(Serial.read());
        if (c == '\r') {
            continue;
        }
        if (c == '\n') {
            cmd_buf_[cmd_len_] = '\0';
            if (strcmp(cmd_buf_, "SCAN") == 0) {
                scanI2cBus("manual request");
            } else if (strcmp(cmd_buf_, "REINIT_TOF") == 0) {
                const uint8_t n = tof_.begin();
                Serial.printf("[Hub] Re-initialized VL53L1X sensors: %u / %u online\n",
                              n, kTofSensorCount);
                scanI2cBus("after ToF re-init");
            } else if (strcmp(cmd_buf_, "RESET_FALL") == 0) {
                fall_detector_.resetState();
                last_fall_state_ = FallState::kNormal;
                Serial.println("[IMU] Fall detector state reset to NORMAL.");
            } else if (strcmp(cmd_buf_, "TEST_ALERT") == 0) {
                Serial.println("[ESP-NOW] Sending manual TEST_ALERT to T-Watch...");
                dispatchAlert(AlertType::kObjectDetected, 200, DirectionZone::kCenter,
                              ProximityZone::kNear, ObjectClass::kPerson, 99,
                              fall_detector_.state());
            } else if (cmd_len_ > 0) {
                Serial.printf("[Hub] Unknown command '%s'. Try: SCAN, REINIT_TOF, RESET_FALL, TEST_ALERT\n",
                              cmd_buf_);
            }
            cmd_len_ = 0;
        } else if (cmd_len_ + 1 < sizeof(cmd_buf_)) {
            cmd_buf_[cmd_len_++] = c;
        }
    }
}

void HapticHub::tick() {
    const uint32_t now = millis();

    pollSerialCommands();

    // 1. Highest priority: MPU6050/MPU6500 fall/accident detection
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
            last_cam_obj_ = cam_pkt.object;
            last_cam_conf_ = cam_pkt.confidence_pct;
            last_cam_dir_ = dir;
            Serial.printf("[CAM] Detected %s (%u%%) at %s\n",
                          objectClassToString(cam_pkt.object),
                          cam_pkt.confidence_pct,
                          directionToString(dir));

            dispatchAlert(AlertType::kObjectDetected, 150, dir,
                          tof_.getSummary().worst_zone, cam_pkt.object,
                          cam_pkt.confidence_pct, fall_detector_.state());
        }
    }

    // 4. Periodic GUI telemetry stream (10 Hz)
    if ((now - last_telem_ms_) >= 100) {
        last_telem_ms_ = now;
        emitTelemetry();
    }

    // 5. Periodic heartbeat so T-Watch knows the headset is alive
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

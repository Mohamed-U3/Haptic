/**
 * @file haptic_protocol.h
 * @brief Shared binary protocol definitions for the Haptic assistive wearable system.
 *
 * This header is shared across all three microcontrollers:
 * - ESP32-CAM (vision node -> sends CamDetectionPacket over UART)
 * - ESP32-S3 N16R8 (headset hub -> receives UART, reads ToF/IMU, sends WatchAlertPacket over ESP-NOW)
 * - LILYGO T-Watch-2020 V3 (wrist unit -> receives WatchAlertPacket over ESP-NOW)
 */

#ifndef HAPTIC_PROTOCOL_H
#define HAPTIC_PROTOCOL_H

#include <stdint.h>

namespace haptic {

/** @brief Wire protocol version for compatibility checks. */
constexpr uint8_t kProtocolVersion = 1;

/** @brief Number of VL53L0X Time-of-Flight sensors on the headset. */
constexpr uint8_t kTofSensorCount = 3;

/** @brief Sentinel value indicating an out-of-range or invalid ToF reading (in mm). */
constexpr uint16_t kDistanceInvalidMm = 0xFFFF;

/**
 * @brief Proximity classification derived from ToF distance measurements.
 */
enum class ProximityZone : uint8_t {
    kClear = 0,     ///< No obstacle within detection range (> 2000 mm).
    kFar = 1,       ///< Distant obstacle (1401 - 2000 mm).
    kMedium = 2,    ///< Approaching obstacle (801 - 1400 mm).
    kNear = 3,      ///< Close obstacle requiring immediate warning (401 - 800 mm).
    kCritical = 4   ///< Imminent collision risk (<= 400 mm).
};

/**
 * @brief Directional sector relative to the user's head orientation.
 */
enum class DirectionZone : uint8_t {
    kLeft = 0,    ///< Obstacle or object on the left side.
    kCenter = 1,  ///< Obstacle or object directly ahead.
    kRight = 2,   ///< Obstacle or object on the right side.
    kAll = 3      ///< Non-directional or omni-directional alert (e.g., fall).
};

/**
 * @brief State of the MPU6050 fall/accident detection state machine.
 */
enum class FallState : uint8_t {
    kNormal = 0,          ///< Normal movement or stationary posture.
    kFreeFall = 1,        ///< Sudden low-G drop detected.
    kImpactDetected = 2,  ///< High-G impact detected; evaluating post-impact immobility.
    kFallConfirmed = 3    ///< Confirmed fall or accident requiring emergency alert.
};

/**
 * @brief Object classes recognized by the ESP32-CAM vision pipeline.
 */
enum class ObjectClass : uint8_t {
    kUnknown = 0,
    kPerson = 1,
    kCar = 2,
    kBicycle = 3,
    kStairs = 4,
    kDoor = 5,
    kChair = 6,
    kTable = 7,
    kWall = 8,
    kObstacle = 9
};

/**
 * @brief High-level category of an alert sent from the ESP32-S3 hub to the T-Watch.
 */
enum class AlertType : uint8_t {
    kHeartbeat = 0,      ///< Periodic status keep-alive.
    kProximity = 1,      ///< Obstacle proximity warning from ToF sensors.
    kObjectDetected = 2, ///< Object recognition event from ESP32-CAM.
    kFallEmergency = 3   ///< Confirmed fall/accident emergency from MPU6050.
};

/**
 * @brief Packet sent from ESP32-CAM to ESP32-S3 over UART (wrapped in framing).
 */
struct __attribute__((packed)) CamDetectionPacket {
    uint8_t version;         ///< Protocol version (kProtocolVersion).
    ObjectClass object;      ///< Detected object class.
    uint8_t confidence_pct;  ///< Detection confidence (0-100%).
    uint8_t bbox_center_x;   ///< Normalized horizontal center (0=left, 128=center, 255=right).
    uint32_t timestamp_ms;   ///< Sender uptime in milliseconds.
};

/**
 * @brief Packet sent from ESP32-S3 hub to LILYGO T-Watch-2020 V3 over ESP-NOW.
 *
 * Total size is well under the 250-byte ESP-NOW payload limit.
 */
struct __attribute__((packed)) WatchAlertPacket {
    uint8_t version;                       ///< Protocol version (kProtocolVersion).
    AlertType type;                        ///< Alert category.
    uint8_t priority;                      ///< Priority level (0 = lowest, 255 = emergency).
    DirectionZone direction;               ///< Primary direction of the hazard or object.
    ProximityZone proximity_zone;          ///< Most urgent proximity zone across ToF sensors.
    uint16_t distances_mm[kTofSensorCount];///< Latest filtered ToF distances [Left, Center, Right].
    ObjectClass object;                    ///< Most recent detected object class.
    uint8_t confidence_pct;                ///< Confidence for the detected object (0-100%).
    FallState fall_state;                  ///< Current fall detector state.
    uint16_t sequence_num;                 ///< Monotonically increasing packet counter.
};

/**
 * @brief Converts an ObjectClass enum value to a human-readable string.
 * @param obj Object class identifier.
 * @return Null-terminated static C-string name.
 */
inline const char* objectClassToString(ObjectClass obj) {
    switch (obj) {
        case ObjectClass::kPerson:   return "person";
        case ObjectClass::kCar:      return "car";
        case ObjectClass::kBicycle:  return "bicycle";
        case ObjectClass::kStairs:   return "stairs";
        case ObjectClass::kDoor:     return "door";
        case ObjectClass::kChair:    return "chair";
        case ObjectClass::kTable:    return "table";
        case ObjectClass::kWall:     return "wall";
        case ObjectClass::kObstacle: return "obstacle";
        case ObjectClass::kUnknown:
        default:                     return "unknown";
    }
}

/**
 * @brief Converts a DirectionZone enum value to a human-readable string.
 * @param dir Direction sector.
 * @return Null-terminated static C-string name.
 */
inline const char* directionToString(DirectionZone dir) {
    switch (dir) {
        case DirectionZone::kLeft:   return "left";
        case DirectionZone::kCenter: return "center";
        case DirectionZone::kRight:  return "right";
        case DirectionZone::kAll:
        default:                     return "all";
    }
}

}  // namespace haptic

#endif  // HAPTIC_PROTOCOL_H

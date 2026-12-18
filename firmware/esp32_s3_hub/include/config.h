/**
 * @file config.h
 * @brief Tunable thresholds, I2C addresses, timing intervals, and wireless settings for ESP32-S3 hub.
 */

#ifndef HAPTIC_S3_CONFIG_H
#define HAPTIC_S3_CONFIG_H

#include <stdint.h>

namespace haptic::config {

// --- I2C Bus & Sensor Addresses ---
constexpr uint32_t kI2cClockHz = 100000;  ///< 100 kHz Standard Mode for reliable breadboard/wire runs.
constexpr uint8_t kTofLeftI2cAddr = 0x30;
constexpr uint8_t kTofCenterI2cAddr = 0x31;
constexpr uint8_t kTofRightI2cAddr = 0x32;
constexpr uint8_t kMpu6050I2cAddr = 0x68;

// --- UART Link to ESP32-CAM ---
constexpr uint32_t kCamUartBaud = 115200;

// --- Proximity Thresholds (millimeters) ---
constexpr uint16_t kDistCriticalMm = 400;
constexpr uint16_t kDistNearMm = 800;
constexpr uint16_t kDistMediumMm = 1400;
constexpr uint16_t kDistFarMm = 2000;

// --- Fall Detection Thresholds ---
constexpr float kFreeFallThresholdG = 0.45f;     ///< Accel magnitude below this signals free-fall.
constexpr float kImpactThresholdG = 2.80f;       ///< Accel magnitude above this signals impact.
constexpr float kStillGyroThresholdRadS = 0.50f; ///< Max gyro magnitude during post-impact stillness.
constexpr uint32_t kFreeFallWindowMs = 600;      ///< Max time from free-fall to impact.
constexpr uint32_t kImmobilityConfirmMs = 1500;  ///< Stillness duration after impact to confirm fall.
constexpr uint32_t kFallAlertResetMs = 5000;     ///< Cooldown before auto-resetting fall alert.

// --- Polling & Alert Timing (milliseconds) ---
constexpr uint32_t kTofPollIntervalMs = 50;
constexpr uint32_t kImuPollIntervalMs = 20;
constexpr uint32_t kProximityAlertIntervalMs = 250;
constexpr uint32_t kHeartbeatIntervalMs = 5000;
constexpr uint8_t kMinCamConfidencePct = 60;

// --- ESP-NOW Peer (LILYGO T-Watch-2020 V3) ---
// Defaults to broadcast (FF:FF:FF:FF:FF:FF) for zero-config bench testing.
// Replace with your T-Watch's printed Wi-Fi STA MAC address for unicast delivery.
constexpr uint8_t kTWatchPeerMac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

}  // namespace haptic::config

#endif  // HAPTIC_S3_CONFIG_H

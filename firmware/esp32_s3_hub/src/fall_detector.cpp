/**
 * @file fall_detector.cpp
 * @brief MPU6050 hardware driver feeding FallDetectorLogic.
 */

#include "fall_detector.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"

namespace haptic {

namespace {
constexpr float kStandardGravityMs2 = 9.80665f;
}  // namespace

bool FallDetector::begin() {
    logic_.reset();
    online_ = mpu_.begin(config::kMpu6050I2cAddr, &Wire);
    if (!online_) {
        Serial.printf("[IMU] WARNING: MPU6050 not found at 0x%02X\n", config::kMpu6050I2cAddr);
        return false;
    }

    mpu_.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu_.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu_.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.printf("[IMU] MPU6050 online at 0x%02X\n", config::kMpu6050I2cAddr);
    return true;
}

FallState FallDetector::poll(uint32_t now_ms) {
    if (!online_) {
        return FallState::kNormal;
    }

    sensors_event_t accel;
    sensors_event_t gyro;
    sensors_event_t temp;
    mpu_.getEvent(&accel, &gyro, &temp);

    ImuSample sample{};
    sample.accel_x_g = accel.acceleration.x / kStandardGravityMs2;
    sample.accel_y_g = accel.acceleration.y / kStandardGravityMs2;
    sample.accel_z_g = accel.acceleration.z / kStandardGravityMs2;
    sample.gyro_x_rads = gyro.gyro.x;
    sample.gyro_y_rads = gyro.gyro.y;
    sample.gyro_z_rads = gyro.gyro.z;

    return logic_.update(sample, now_ms);
}

}  // namespace haptic

/**
 * @file fall_detector.cpp
 * @brief Direct I2C driver for MPU6050 / MPU6500 / MPU9250 feeding FallDetectorLogic.
 */

#include "fall_detector.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"

namespace haptic {

namespace {

constexpr uint8_t kRegConfig = 0x1A;
constexpr uint8_t kRegGyroConfig = 0x1B;
constexpr uint8_t kRegAccelConfig = 0x1C;
constexpr uint8_t kRegAccelXoutH = 0x3B;
constexpr uint8_t kRegPwrMgmt1 = 0x6B;
constexpr uint8_t kRegWhoAmI = 0x75;

// Scale factors for +/-8g (4096 LSB/g) and +/-500 deg/s (65.5 LSB/(deg/s))
constexpr float kAccelLsbPerG = 4096.0f;
constexpr float kGyroLsbPerDegS = 65.5f;
constexpr float kDegToRad = 0.0174532925f;

const char* imuModelName(uint8_t who_am_i) {
    switch (who_am_i) {
        case 0x68: return "MPU6050";
        case 0x70: return "MPU6500";
        case 0x71: return "MPU9250";
        case 0x73: return "MPU9255";
        case 0x98: return "MPU6050 (clone)";
        default:   return nullptr;
    }
}

}  // namespace

bool FallDetector::writeReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(config::kMpu6050I2cAddr);
    Wire.write(reg);
    Wire.write(val);
    return Wire.endTransmission() == 0;
}

int FallDetector::readReg(uint8_t reg) {
    Wire.beginTransmission(config::kMpu6050I2cAddr);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) {
        return -1;
    }
    if (Wire.requestFrom(config::kMpu6050I2cAddr, static_cast<uint8_t>(1)) != 1) {
        return -1;
    }
    return Wire.read();
}

bool FallDetector::begin() {
    logic_.reset();
    online_ = false;

    const int who = readReg(kRegWhoAmI);
    if (who < 0) {
        Serial.printf("[IMU] WARNING: No IMU response at 0x%02X\n", config::kMpu6050I2cAddr);
        return false;
    }

    const char* model = imuModelName(static_cast<uint8_t>(who));
    if (!model) {
        Serial.printf("[IMU] WARNING: Unknown WHO_AM_I=0x%02X at 0x%02X\n",
                      who, config::kMpu6050I2cAddr);
        return false;
    }

    // Wake up device (clear sleep bit), set DLPF ~20 Hz, +/-500 deg/s, +/-8g
    if (!writeReg(kRegPwrMgmt1, 0x00) ||
        !writeReg(kRegConfig, 0x04) ||
        !writeReg(kRegGyroConfig, 0x08) ||
        !writeReg(kRegAccelConfig, 0x10)) {
        Serial.println("[IMU] WARNING: Failed to write IMU configuration registers");
        return false;
    }

    online_ = true;
    who_am_i_ = static_cast<uint8_t>(who);
    Serial.printf("[IMU] %s (WHO_AM_I=0x%02X) online at 0x%02X\n",
                  model, who, config::kMpu6050I2cAddr);
    return true;
}

FallState FallDetector::poll(uint32_t now_ms) {
    if (!online_) {
        return FallState::kNormal;
    }

    Wire.beginTransmission(config::kMpu6050I2cAddr);
    Wire.write(kRegAccelXoutH);
    if (Wire.endTransmission(false) != 0) {
        return logic_.state();
    }

    constexpr uint8_t kBurstBytes = 14;
    if (Wire.requestFrom(config::kMpu6050I2cAddr, kBurstBytes) != kBurstBytes) {
        return logic_.state();
    }

    uint8_t raw[kBurstBytes];
    for (uint8_t i = 0; i < kBurstBytes; ++i) {
        raw[i] = Wire.read();
    }

    auto toInt16 = [](uint8_t hi, uint8_t lo) -> int16_t {
        return static_cast<int16_t>((static_cast<uint16_t>(hi) << 8) | lo);
    };

    ImuSample sample{};
    sample.accel_x_g = static_cast<float>(toInt16(raw[0], raw[1])) / kAccelLsbPerG;
    sample.accel_y_g = static_cast<float>(toInt16(raw[2], raw[3])) / kAccelLsbPerG;
    sample.accel_z_g = static_cast<float>(toInt16(raw[4], raw[5])) / kAccelLsbPerG;
    // raw[6..7] is temperature
    sample.gyro_x_rads =
        (static_cast<float>(toInt16(raw[8], raw[9])) / kGyroLsbPerDegS) * kDegToRad;
    sample.gyro_y_rads =
        (static_cast<float>(toInt16(raw[10], raw[11])) / kGyroLsbPerDegS) * kDegToRad;
    sample.gyro_z_rads =
        (static_cast<float>(toInt16(raw[12], raw[13])) / kGyroLsbPerDegS) * kDegToRad;

    last_sample_ = sample;
    return logic_.update(sample, now_ms);
}

}  // namespace haptic

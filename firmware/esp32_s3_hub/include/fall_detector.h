/**
 * @file fall_detector.h
 * @brief Direct I2C IMU driver (MPU6050 / MPU6500 / MPU9250) wrapping FallDetectorLogic.
 */

#ifndef HAPTIC_FALL_DETECTOR_H
#define HAPTIC_FALL_DETECTOR_H

#include <stdint.h>

#include "fall_logic.h"

namespace haptic {

/**
 * @brief Reads an MPU6050/MPU6500-compatible IMU over I2C and feeds FallDetectorLogic.
 */
class FallDetector {
public:
    /**
     * @brief Initializes the IMU at config::kMpu6050I2cAddr (+/-8g accel, +/-500 deg/s gyro).
     * @return true if a supported IMU (WHO_AM_I 0x68/0x70/0x71/0x98) initialized cleanly.
     */
    bool begin();

    /**
     * @brief Samples the IMU and advances the fall detection state machine.
     * @param now_ms Current millis() timestamp.
     * @return Updated FallState.
     */
    FallState poll(uint32_t now_ms);

    /** @brief Returns true if the IMU initialized successfully. */
    bool isOnline() const { return online_; }

    /** @brief Returns the latest FallState. */
    FallState state() const { return logic_.state(); }

    /** @brief Returns the most recently sampled IMU accel/gyro values. */
    const ImuSample& lastSample() const { return last_sample_; }

    /** @brief Returns the detected IMU WHO_AM_I register byte (0 if offline). */
    uint8_t whoAmI() const { return who_am_i_; }

    /** @brief Resets the fall state machine back to kNormal. */
    void resetState() { logic_.reset(); }

private:
    static bool writeReg(uint8_t reg, uint8_t val);
    static int readReg(uint8_t reg);

    FallDetectorLogic logic_;
    ImuSample last_sample_{};
    uint8_t who_am_i_ = 0;
    bool online_ = false;
};

}  // namespace haptic

#endif  // HAPTIC_FALL_DETECTOR_H

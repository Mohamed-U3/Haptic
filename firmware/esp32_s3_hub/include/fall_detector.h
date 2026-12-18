/**
 * @file fall_detector.h
 * @brief MPU6050 hardware driver wrapping FallDetectorLogic.
 */

#ifndef HAPTIC_FALL_DETECTOR_H
#define HAPTIC_FALL_DETECTOR_H

#include <Adafruit_MPU6050.h>
#include <stdint.h>

#include "fall_logic.h"

namespace haptic {

/**
 * @brief Reads an MPU6050 over I2C and feeds samples into FallDetectorLogic.
 */
class FallDetector {
public:
    /**
     * @brief Initializes the MPU6050 sensor at config::kMpu6050I2cAddr.
     * @return true if the MPU6050 was detected and configured.
     */
    bool begin();

    /**
     * @brief Samples the MPU6050 and advances the fall detection state machine.
     * @param now_ms Current millis() timestamp.
     * @return Updated FallState.
     */
    FallState poll(uint32_t now_ms);

    /** @brief Returns true if the MPU6050 initialized successfully. */
    bool isOnline() const { return online_; }

    /** @brief Returns the latest FallState. */
    FallState state() const { return logic_.state(); }

private:
    Adafruit_MPU6050 mpu_;
    FallDetectorLogic logic_;
    bool online_ = false;
};

}  // namespace haptic

#endif  // HAPTIC_FALL_DETECTOR_H

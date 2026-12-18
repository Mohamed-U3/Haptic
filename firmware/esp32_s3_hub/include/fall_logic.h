/**
 * @file fall_logic.h
 * @brief Hardware-independent 4-state fall/accident detection state machine.
 */

#ifndef HAPTIC_FALL_LOGIC_H
#define HAPTIC_FALL_LOGIC_H

#include <math.h>
#include <stdint.h>

#include "config.h"
#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief IMU sample in SI units used by FallDetectorLogic.
 */
struct ImuSample {
    float accel_x_g;     ///< Linear acceleration X in g (1g = 9.80665 m/s^2).
    float accel_y_g;     ///< Linear acceleration Y in g.
    float accel_z_g;     ///< Linear acceleration Z in g.
    float gyro_x_rads;   ///< Angular velocity X in rad/s.
    float gyro_y_rads;   ///< Angular velocity Y in rad/s.
    float gyro_z_rads;   ///< Angular velocity Z in rad/s.
};

/**
 * @brief State machine that detects falls from accelerometer and gyroscope streams.
 *
 * Transitions:
 * - kNormal -> kFreeFall when |a| < kFreeFallThresholdG
 * - kNormal / kFreeFall -> kImpactDetected when |a| > kImpactThresholdG
 * - kImpactDetected -> kFallConfirmed when |gyro| stays below kStillGyroThresholdRadS
 *   for at least kImmobilityConfirmMs milliseconds.
 */
class FallDetectorLogic {
public:
    /** @brief Resets the state machine back to kNormal. */
    void reset() {
        state_ = FallState::kNormal;
        state_enter_ms_ = 0;
        still_start_ms_ = 0;
        still_active_ = false;
    }

    /**
     * @brief Processes one IMU sample and updates the fall detection state.
     * @param sample Current accelerometer (g) and gyroscope (rad/s) readings.
     * @param now_ms Current monotonic timestamp in milliseconds.
     * @return Updated FallState.
     */
    FallState update(const ImuSample& sample, uint32_t now_ms) {
        const float accel_mag_g = sqrtf(sample.accel_x_g * sample.accel_x_g +
                                        sample.accel_y_g * sample.accel_y_g +
                                        sample.accel_z_g * sample.accel_z_g);
        const float gyro_mag_rads = sqrtf(sample.gyro_x_rads * sample.gyro_x_rads +
                                          sample.gyro_y_rads * sample.gyro_y_rads +
                                          sample.gyro_z_rads * sample.gyro_z_rads);

        switch (state_) {
            case FallState::kNormal:
                if (accel_mag_g < config::kFreeFallThresholdG) {
                    enterState(FallState::kFreeFall, now_ms);
                } else if (accel_mag_g > config::kImpactThresholdG) {
                    enterState(FallState::kImpactDetected, now_ms);
                }
                break;

            case FallState::kFreeFall:
                if (accel_mag_g > config::kImpactThresholdG) {
                    enterState(FallState::kImpactDetected, now_ms);
                } else if ((now_ms - state_enter_ms_) > config::kFreeFallWindowMs) {
                    enterState(FallState::kNormal, now_ms);
                }
                break;

            case FallState::kImpactDetected:
                if (gyro_mag_rads <= config::kStillGyroThresholdRadS) {
                    if (!still_active_) {
                        still_active_ = true;
                        still_start_ms_ = now_ms;
                    } else if ((now_ms - still_start_ms_) >= config::kImmobilityConfirmMs) {
                        enterState(FallState::kFallConfirmed, now_ms);
                    }
                } else {
                    still_active_ = false;
                    // If user keeps moving actively well after impact, cancel alert.
                    if ((now_ms - state_enter_ms_) > (config::kImmobilityConfirmMs * 2)) {
                        enterState(FallState::kNormal, now_ms);
                    }
                }
                break;

            case FallState::kFallConfirmed:
                if ((now_ms - state_enter_ms_) >= config::kFallAlertResetMs) {
                    enterState(FallState::kNormal, now_ms);
                }
                break;
        }
        return state_;
    }

    /** @brief Returns the current FallState. */
    FallState state() const { return state_; }

private:
    void enterState(FallState next, uint32_t now_ms) {
        state_ = next;
        state_enter_ms_ = now_ms;
        still_active_ = false;
        still_start_ms_ = 0;
    }

    FallState state_ = FallState::kNormal;
    uint32_t state_enter_ms_ = 0;
    uint32_t still_start_ms_ = 0;
    bool still_active_ = false;
};

}  // namespace haptic

#endif  // HAPTIC_FALL_LOGIC_H

/**
 * @file haptic_feedback.h
 * @brief Non-blocking directional and urgency vibration pattern engine for T-Watch-2020 V3.
 */

#ifndef HAPTIC_TWATCH_HAPTIC_FEEDBACK_H
#define HAPTIC_TWATCH_HAPTIC_FEEDBACK_H

#include <stdint.h>

#include "config.h"
#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Named tactile vibration patterns distinguishable by touch alone.
 */
enum class HapticPattern : uint8_t {
    kNone = 0,
    kLeftSingle,      ///< 1 crisp pulse: obstacle/object on LEFT.
    kCenterDouble,    ///< 2 crisp pulses: obstacle/object in CENTER.
    kRightTriple,     ///< 3 quick pulses: obstacle/object on RIGHT.
    kCriticalBurst,   ///< Strong rapid buzz: imminent obstacle (<= 400 mm).
    kFallEmergency    ///< Long repeated SOS buzz: confirmed fall/accident.
};

/**
 * @brief Drives the T-Watch vibration motor with non-blocking multi-pulse patterns.
 */
class HapticFeedback {
public:
    /**
     * @brief Initializes the T-Watch motor driver.
     * @param watch Pointer to initialized TTGOClass singleton.
     */
    void begin(TTGOClass* watch);

    /**
     * @brief Starts a tactile pattern immediately (higher priority interrupts lower).
     * @param pattern Pattern to play.
     * @param priority Alert priority (0..255).
     */
    void play(HapticPattern pattern, uint8_t priority = 128);

    /**
     * @brief Immediately stops any active vibration pattern and turns off the motor.
     */
    void stop();

    /**
     * @brief Maps a DirectionZone and ProximityZone to an appropriate HapticPattern.
     */
    static HapticPattern selectPattern(DirectionZone dir, ProximityZone prox, AlertType type);

    /**
     * @brief Single timed on/off step in a vibration pattern.
     */
    struct Step {
        bool motor_on;
        uint16_t duration_ms;
    };

    /**
     * @brief Advances the non-blocking pulse state machine. Call every loop().
     * @param now_ms Current millis() timestamp.
     */
    void tick(uint32_t now_ms);

private:
    static const Step* getSteps(HapticPattern pattern, uint8_t& out_count);
    static void setMotor(bool on);

    TTGOClass* watch_ = nullptr;
    const Step* active_steps_ = nullptr;
    uint8_t step_count_ = 0;
    uint8_t step_idx_ = 0;
    uint8_t active_priority_ = 0;
    uint32_t step_start_ms_ = 0;
};

}  // namespace haptic

#endif  // HAPTIC_TWATCH_HAPTIC_FEEDBACK_H

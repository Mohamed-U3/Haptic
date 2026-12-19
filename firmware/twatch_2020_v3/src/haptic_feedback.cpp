/**
 * @file haptic_feedback.cpp
 * @brief Implementation of non-blocking tactile vibration patterns for T-Watch-2020 V3.
 */

#include "haptic_feedback.h"

#include <Arduino.h>

namespace haptic {

namespace {

constexpr HapticFeedback::Step kStepsLeft[] = {
    {true, 130}, {false, 60},
};

constexpr HapticFeedback::Step kStepsCenter[] = {
    {true, 100}, {false, 80}, {true, 100}, {false, 60},
};

constexpr HapticFeedback::Step kStepsRight[] = {
    {true, 75}, {false, 65}, {true, 75}, {false, 65}, {true, 75}, {false, 60},
};

constexpr HapticFeedback::Step kStepsCritical[] = {
    {true, 260}, {false, 60}, {true, 260}, {false, 60},
};

constexpr HapticFeedback::Step kStepsEmergency[] = {
    {true, 120}, {false, 80}, {true, 120}, {false, 80}, {true, 120}, {false, 180},
    {true, 350}, {false, 120}, {true, 350}, {false, 120}, {true, 350}, {false, 100},
};

}  // namespace

void HapticFeedback::setMotor(bool on) {
    digitalWrite(MOTOR_PIN, on ? HIGH : LOW);
}

void HapticFeedback::begin(TTGOClass* watch) {
    watch_ = watch;
    pinMode(MOTOR_PIN, OUTPUT);
    setMotor(false);
}

const HapticFeedback::Step* HapticFeedback::getSteps(HapticPattern pattern, uint8_t& out_count) {
    switch (pattern) {
        case HapticPattern::kLeftSingle:
            out_count = sizeof(kStepsLeft) / sizeof(kStepsLeft[0]);
            return kStepsLeft;
        case HapticPattern::kCenterDouble:
            out_count = sizeof(kStepsCenter) / sizeof(kStepsCenter[0]);
            return kStepsCenter;
        case HapticPattern::kRightTriple:
            out_count = sizeof(kStepsRight) / sizeof(kStepsRight[0]);
            return kStepsRight;
        case HapticPattern::kCriticalBurst:
            out_count = sizeof(kStepsCritical) / sizeof(kStepsCritical[0]);
            return kStepsCritical;
        case HapticPattern::kFallEmergency:
            out_count = sizeof(kStepsEmergency) / sizeof(kStepsEmergency[0]);
            return kStepsEmergency;
        case HapticPattern::kNone:
        default:
            out_count = 0;
            return nullptr;
    }
}

HapticPattern HapticFeedback::selectPattern(DirectionZone dir, ProximityZone prox,
                                            AlertType type) {
    if (type == AlertType::kFallEmergency) {
        return HapticPattern::kFallEmergency;
    }
    if (type == AlertType::kProximity && prox == ProximityZone::kCritical) {
        return HapticPattern::kCriticalBurst;
    }
    switch (dir) {
        case DirectionZone::kLeft:   return HapticPattern::kLeftSingle;
        case DirectionZone::kRight:  return HapticPattern::kRightTriple;
        case DirectionZone::kCenter:
        case DirectionZone::kAll:
        default:                     return HapticPattern::kCenterDouble;
    }
}

void HapticFeedback::play(HapticPattern pattern, uint8_t priority) {
    // Do not interrupt a higher-priority pattern currently in progress.
    if (active_steps_ && priority < active_priority_) {
        return;
    }

    uint8_t count = 0;
    const Step* steps = getSteps(pattern, count);
    if (!steps || count == 0) {
        return;
    }

    active_steps_ = steps;
    step_count_ = count;
    step_idx_ = 0;
    active_priority_ = priority;
    step_start_ms_ = millis();

    setMotor(active_steps_[0].motor_on);
}

void HapticFeedback::stop() {
    setMotor(false);
    active_steps_ = nullptr;
    step_count_ = 0;
    step_idx_ = 0;
    active_priority_ = 0;
}

void HapticFeedback::tick(uint32_t now_ms) {
    if (!active_steps_) {
        return;
    }
    if ((now_ms - step_start_ms_) < active_steps_[step_idx_].duration_ms) {
        return;
    }

    ++step_idx_;
    if (step_idx_ >= step_count_) {
        setMotor(false);
        active_steps_ = nullptr;
        step_count_ = 0;
        active_priority_ = 0;
        return;
    }

    step_start_ms_ = now_ms;
    setMotor(active_steps_[step_idx_].motor_on);
}

}  // namespace haptic

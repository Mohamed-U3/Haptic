/**
 * @file proximity_logic.h
 * @brief Hardware-independent proximity classification and directional hazard selection.
 */

#ifndef HAPTIC_PROXIMITY_LOGIC_H
#define HAPTIC_PROXIMITY_LOGIC_H

#include <stdint.h>

#include "config.h"
#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Classifies a single ToF distance reading (mm) into a ProximityZone.
 * @param distance_mm Filtered distance in millimeters (or kDistanceInvalidMm).
 * @return Corresponding ProximityZone.
 */
inline ProximityZone classifyProximity(uint16_t distance_mm) {
    if (distance_mm == kDistanceInvalidMm || distance_mm > config::kDistFarMm) {
        return ProximityZone::kClear;
    }
    if (distance_mm <= config::kDistCriticalMm) {
        return ProximityZone::kCritical;
    }
    if (distance_mm <= config::kDistNearMm) {
        return ProximityZone::kNear;
    }
    if (distance_mm <= config::kDistMediumMm) {
        return ProximityZone::kMedium;
    }
    return ProximityZone::kFar;
}

/**
 * @brief Summary of the most urgent obstacle across all 3 ToF sensors.
 */
struct ProximitySummary {
    ProximityZone worst_zone = ProximityZone::kClear;
    DirectionZone nearest_direction = DirectionZone::kCenter;
    uint16_t nearest_distance_mm = kDistanceInvalidMm;
};

/**
 * @brief Evaluates [Left, Center, Right] ToF readings and selects the closest hazard.
 * @param distances_mm Array of 3 distances in millimeters.
 * @return ProximitySummary describing the most urgent obstacle.
 */
inline ProximitySummary summarizeProximity(const uint16_t distances_mm[kTofSensorCount]) {
    ProximitySummary summary;
    for (uint8_t i = 0; i < kTofSensorCount; ++i) {
        const uint16_t d = distances_mm[i];
        if (d < summary.nearest_distance_mm) {
            summary.nearest_distance_mm = d;
            summary.nearest_direction = static_cast<DirectionZone>(i);
        }
    }
    summary.worst_zone = classifyProximity(summary.nearest_distance_mm);
    return summary;
}

}  // namespace haptic

#endif  // HAPTIC_PROXIMITY_LOGIC_H

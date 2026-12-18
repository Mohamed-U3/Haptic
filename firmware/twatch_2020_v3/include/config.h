/**
 * @file config.h
 * @brief Hardware selection and feedback configuration for LILYGO T-Watch-2020 V3.
 */

#ifndef HAPTIC_TWATCH_CONFIG_H
#define HAPTIC_TWATCH_CONFIG_H

#ifndef LILYGO_WATCH_2020_V3
#define LILYGO_WATCH_2020_V3
#endif

#include <LilyGoWatch.h>

namespace haptic::twatch_config {

/** @brief Default vibration pulse duration for medium/near obstacle alerts (ms). */
constexpr uint16_t kVibeShortMs = 120;

/** @brief Vibration pulse duration for critical obstacle alerts (ms). */
constexpr uint16_t kVibeCriticalMs = 300;

/** @brief Vibration pulse duration for confirmed fall emergencies (ms). */
constexpr uint16_t kVibeEmergencyMs = 600;

}  // namespace haptic::twatch_config

#endif  // HAPTIC_TWATCH_CONFIG_H

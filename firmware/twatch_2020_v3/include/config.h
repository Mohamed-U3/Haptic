/**
 * @file config.h
 * @brief Hardware selection, haptic timings, and audio/UI settings for LILYGO T-Watch-2020 V3.
 */

#ifndef HAPTIC_TWATCH_CONFIG_H
#define HAPTIC_TWATCH_CONFIG_H

#ifndef LILYGO_WATCH_2020_V3
#define LILYGO_WATCH_2020_V3
#endif

#include <LilyGoWatch.h>

namespace haptic::twatch_config {

// --- Speaker Audio Settings (MAX98357A over I2S) ---
constexpr float kSpeakerGain = 1.6f;               ///< Output volume gain (0.0 .. 3.9).
constexpr uint32_t kObjectSpeakCooldownMs = 2500;  ///< Min gap between spoken object alerts.
constexpr uint32_t kProxSpeakCooldownMs = 2000;    ///< Min gap between spoken obstacle alerts.
constexpr uint32_t kProxBeepCooldownMs = 600;      ///< Min gap between proximity alarm beeps.

// --- Battery Monitoring ---
constexpr int kLowBatteryThresholdPct = 20;         ///< Trigger low-battery alert at/below 20%.
constexpr uint32_t kLowBatteryWarnIntervalMs = 60000; ///< Repeat low-battery audio every 60 s.
constexpr uint32_t kBatteryPollIntervalMs = 5000;   ///< Check AXP202 battery every 5 s.

// --- Display & Link Settings ---
constexpr uint8_t kDisplayBrightness = 140;        ///< TFT backlight (0 .. 255).
constexpr uint32_t kLinkTimeoutMs = 12000;         ///< Headset considered disconnected after 12 s.
constexpr uint32_t kUiRefreshIntervalMs = 250;     ///< Periodic UI refresh rate.

}  // namespace haptic::twatch_config

#endif  // HAPTIC_TWATCH_CONFIG_H

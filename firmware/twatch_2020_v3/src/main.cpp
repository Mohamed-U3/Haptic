/**
 * @file main.cpp
 * @brief Arduino entry point for the Haptic LILYGO T-Watch-2020 V3 wrist feedback unit.
 */

#include <Arduino.h>

#include "audio_feedback.h"
#include "config.h"
#include "espnow_receiver.h"
#include "haptic_feedback.h"
#include "haptic_protocol.h"
#include "watch_ui.h"

namespace {

TTGOClass* g_watch = nullptr;
haptic::EspNowReceiver g_receiver;
haptic::HapticFeedback g_haptics;
haptic::AudioFeedback g_audio;
haptic::WatchUi g_ui;
uint32_t g_last_batt_poll_ms = 0;
uint32_t g_last_low_batt_warn_ms = 0;
bool g_low_batt_warned_once = false;

void handleAlert(const haptic::WatchAlertPacket& pkt, uint32_t now_ms) {
    g_ui.onAlert(pkt, now_ms);

    switch (pkt.type) {
        case haptic::AlertType::kFallEmergency:
            Serial.println("[T-Watch] EMERGENCY: Fall detected! Triggering SOS & alarm.");
            g_haptics.play(haptic::HapticPattern::kFallEmergency, 255);
            g_audio.playFallEmergencyAlarm();
            break;

        case haptic::AlertType::kProximity: {
            Serial.printf("[T-Watch] Obstacle %s (zone=%u, L=%u C=%u R=%u mm)\n",
                          haptic::directionToString(pkt.direction),
                          static_cast<unsigned>(pkt.proximity_zone),
                          pkt.distances_mm[0], pkt.distances_mm[1], pkt.distances_mm[2]);

            const haptic::HapticPattern pat =
                haptic::HapticFeedback::selectPattern(pkt.direction, pkt.proximity_zone, pkt.type);
            g_haptics.play(pat, pkt.priority);
            g_audio.announceProximity(pkt.direction, pkt.proximity_zone, now_ms);
            break;
        }

        case haptic::AlertType::kObjectDetected: {
            Serial.printf("[T-Watch] Object: %s (%u%%) on %s\n",
                          haptic::objectClassToString(pkt.object),
                          pkt.confidence_pct,
                          haptic::directionToString(pkt.direction));

            const haptic::HapticPattern pat =
                haptic::HapticFeedback::selectPattern(pkt.direction, pkt.proximity_zone, pkt.type);
            g_haptics.play(pat, pkt.priority);
            g_audio.announceObject(pkt.object, pkt.direction, now_ms);
            break;
        }

        case haptic::AlertType::kHeartbeat:
        default:
            break;
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(250);
    Serial.println("\n=== Haptic LILYGO T-Watch-2020 V3 Boot ===");

    g_watch = TTGOClass::getWatch();
    g_watch->begin();

    g_haptics.begin(g_watch);
    g_audio.begin(g_watch);
    g_ui.begin(g_watch);
    g_receiver.begin();

    // Startup confirmation chime + gentle pulse
    g_haptics.play(haptic::HapticPattern::kCenterDouble, 100);
    g_audio.speak("haptic ready");
}

void loop() {
    const uint32_t now = millis();

    haptic::WatchAlertPacket pkt{};
    if (g_receiver.takeLatestAlert(pkt)) {
        handleAlert(pkt, now);
    }

    g_haptics.tick(now);
    g_ui.tick(now);

    // Periodic low-battery check (speaks "low battery" every 60s when <= 20% and not charging)
    if (g_watch && g_watch->power &&
        (now - g_last_batt_poll_ms) >= haptic::twatch_config::kBatteryPollIntervalMs) {
        g_last_batt_poll_ms = now;
        const int batt = g_watch->power->getBattPercentage();
        const bool charging = g_watch->power->isChargeing();
        if (!charging && batt >= 0 && batt <= haptic::twatch_config::kLowBatteryThresholdPct) {
            if (!g_low_batt_warned_once ||
                (now - g_last_low_batt_warn_ms) >= haptic::twatch_config::kLowBatteryWarnIntervalMs) {
                g_low_batt_warned_once = true;
                g_last_low_batt_warn_ms = now;
                Serial.printf("[Battery] LOW BATTERY (%d%%)! Playing audio warning.\n", batt);
                g_haptics.play(haptic::HapticPattern::kCenterDouble, 200);
                g_audio.playLowBatteryAlarm();
            }
        } else if (charging || batt > (haptic::twatch_config::kLowBatteryThresholdPct + 3)) {
            g_low_batt_warned_once = false;
        }
    }

    delay(5);
}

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
    delay(5);
}

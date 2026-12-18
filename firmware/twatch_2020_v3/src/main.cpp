/**
 * @file main.cpp
 * @brief Arduino entry point for the Haptic LILYGO T-Watch-2020 V3 wrist unit.
 */

#include <Arduino.h>

#include "config.h"
#include "espnow_receiver.h"
#include "haptic_protocol.h"

namespace {

TTGOClass* g_watch = nullptr;
haptic::EspNowReceiver g_receiver;

void vibratePulse(uint16_t duration_ms) {
    if (!g_watch || !g_watch->motor) {
        return;
    }
    g_watch->motor->onec(duration_ms);
}

void handleAlert(const haptic::WatchAlertPacket& pkt) {
    switch (pkt.type) {
        case haptic::AlertType::kFallEmergency:
            Serial.println("[T-Watch] EMERGENCY: Fall detected! Triggering alarm.");
            vibratePulse(haptic::twatch_config::kVibeEmergencyMs);
            // Phase 3: Play emergency voice/alarm audio over I2S speaker (MAX98357A).
            break;

        case haptic::AlertType::kProximity:
            Serial.printf("[T-Watch] Obstacle %s (zone=%u, L=%u C=%u R=%u mm)\n",
                          haptic::directionToString(pkt.direction),
                          static_cast<unsigned>(pkt.proximity_zone),
                          pkt.distances_mm[0], pkt.distances_mm[1], pkt.distances_mm[2]);
            if (pkt.proximity_zone == haptic::ProximityZone::kCritical) {
                vibratePulse(haptic::twatch_config::kVibeCriticalMs);
            } else {
                vibratePulse(haptic::twatch_config::kVibeShortMs);
            }
            break;

        case haptic::AlertType::kObjectDetected:
            Serial.printf("[T-Watch] Object: %s (%u%%) on %s\n",
                          haptic::objectClassToString(pkt.object),
                          pkt.confidence_pct,
                          haptic::directionToString(pkt.direction));
            vibratePulse(haptic::twatch_config::kVibeShortMs);
            // Phase 3: Announce object class via I2S speaker TTS / pre-recorded WAV clips.
            break;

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
    g_watch->motor_begin();

    g_receiver.begin();
}

void loop() {
    haptic::WatchAlertPacket pkt{};
    if (g_receiver.takeLatestAlert(pkt)) {
        handleAlert(pkt);
    }
    delay(10);
}

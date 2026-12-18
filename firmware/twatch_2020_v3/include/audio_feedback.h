/**
 * @file audio_feedback.h
 * @brief Offline I2S speaker TTS (ESP8266SAM) and proximity/emergency tone synthesizer.
 */

#ifndef HAPTIC_TWATCH_AUDIO_FEEDBACK_H
#define HAPTIC_TWATCH_AUDIO_FEEDBACK_H

#include <AudioOutputI2S.h>
#include <ESP8266SAM.h>
#include <stdint.h>

#include "config.h"
#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Drives the T-Watch-2020 V3 MAX98357A I2S speaker for spoken alerts and alarm tones.
 */
class AudioFeedback {
public:
    /**
     * @brief Enables AXP202 LDO3 speaker power and configures I2S output pins.
     * @param watch Pointer to initialized TTGOClass singleton.
     * @return true if I2S output initialized cleanly.
     */
    bool begin(TTGOClass* watch);

    /**
     * @brief Speaks an arbitrary English phrase offline via ESP8266SAM.
     * @param phrase Null-terminated English text (e.g., "person left").
     */
    void speak(const char* phrase);

    /**
     * @brief Speaks a detected object and direction (rate-limited by kObjectSpeakCooldownMs).
     * @param obj Detected ObjectClass.
     * @param dir DirectionZone (Left/Center/Right).
     * @param now_ms Current millis() timestamp.
     */
    void announceObject(ObjectClass obj, DirectionZone dir, uint32_t now_ms);

    /**
     * @brief Plays an audible proximity warning beep (higher pitch = closer obstacle).
     * @param zone ProximityZone (kMedium, kNear, kCritical).
     * @param now_ms Current millis() timestamp.
     */
    void playProximityBeep(ProximityZone zone, uint32_t now_ms);

    /**
     * @brief Plays a loud 2-tone siren and speaks "emergency, fall detected".
     */
    void playFallEmergencyAlarm();

private:
    void playTone(float freq_hz, uint16_t duration_ms, float amplitude = 0.45f);

    AudioOutputI2S* i2s_out_ = nullptr;
    ESP8266SAM* sam_ = nullptr;
    bool ready_ = false;
    uint32_t last_speak_ms_ = 0;
    uint32_t last_beep_ms_ = 0;
};

}  // namespace haptic

#endif  // HAPTIC_TWATCH_AUDIO_FEEDBACK_H

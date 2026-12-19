/**
 * @file audio_feedback.cpp
 * @brief Implementation of offline I2S TTS (ESP8266SAM) and proximity/emergency tones.
 */

#include "audio_feedback.h"

#include <Arduino.h>
#include <math.h>
#include <stdio.h>

namespace haptic {

namespace {
constexpr uint32_t kToneSampleRate = 22050;
constexpr float kTwoPi = 6.28318530718f;
}  // namespace

bool AudioFeedback::begin(TTGOClass* watch) {
    if (!watch) {
        return false;
    }

    // Power on the MAX98357A I2S speaker amplifier via AXP202 LDO3.
    watch->enableLDO3(true);
    delay(20);

    i2s_out_ = new AudioOutputI2S();
    i2s_out_->SetPinout(TWATCH_DAC_IIS_BCK, TWATCH_DAC_IIS_WS, TWATCH_DAC_IIS_DOUT);
    i2s_out_->SetGain(twatch_config::kSpeakerGain);

    sam_ = new ESP8266SAM();
    sam_->SetVoice(ESP8266SAM::VOICE_SAM);
    sam_->SetSpeed(90);  // Slightly slower than default (72) for clearer articulation
    sam_->SetPitch(60);

    ready_ = true;
    Serial.printf("[Audio] I2S MAX98357A ready (BCK=%d, WS=%d, DOUT=%d)\n",
                  TWATCH_DAC_IIS_BCK, TWATCH_DAC_IIS_WS, TWATCH_DAC_IIS_DOUT);
    return true;
}

void AudioFeedback::speak(const char* phrase) {
    if (!ready_ || !i2s_out_ || !sam_ || !phrase) {
        return;
    }
    Serial.printf("[Audio] Speaking: \"%s\"\n", phrase);
    sam_->Say(i2s_out_, phrase);
}

void AudioFeedback::announceObject(ObjectClass obj, DirectionZone dir, uint32_t now_ms) {
    if (!ready_ || obj == ObjectClass::kUnknown) {
        return;
    }
    if ((now_ms - last_speak_ms_) < twatch_config::kObjectSpeakCooldownMs) {
        return;
    }
    last_speak_ms_ = now_ms;

    char phrase[48];
    const char* dir_word = (dir == DirectionZone::kLeft)    ? "left"
                           : (dir == DirectionZone::kRight) ? "right"
                                                            : "front";
    snprintf(phrase, sizeof(phrase), "%s %s", objectClassToString(obj), dir_word);
    speak(phrase);
}

void AudioFeedback::announceProximity(DirectionZone dir, ProximityZone zone, uint32_t now_ms) {
    if (!ready_ || zone < ProximityZone::kMedium) {
        return;
    }

    const bool dir_changed = (dir != last_prox_dir_);
    const bool escalated_critical =
        (zone == ProximityZone::kCritical && last_prox_zone_ != ProximityZone::kCritical);
    const bool cooldown_elapsed =
        (now_ms - last_prox_speak_ms_) >= twatch_config::kProxSpeakCooldownMs;

    if (dir_changed || escalated_critical || cooldown_elapsed) {
        last_prox_speak_ms_ = now_ms;
        last_prox_dir_ = dir;
        last_prox_zone_ = zone;

        const char* dir_word = (dir == DirectionZone::kLeft)    ? "left"
                               : (dir == DirectionZone::kRight) ? "right"
                                                                : "front";
        char phrase[48];
        if (zone == ProximityZone::kCritical) {
            playTone(1500.0f, 70, 0.55f);
            snprintf(phrase, sizeof(phrase), "stop, %s", dir_word);
        } else {
            snprintf(phrase, sizeof(phrase), "object %s", dir_word);
        }
        speak(phrase);
    } else {
        playProximityBeep(zone, now_ms);
    }
}

void AudioFeedback::playProximityBeep(ProximityZone zone, uint32_t now_ms) {
    if (!ready_ || zone < ProximityZone::kMedium) {
        return;
    }
    const uint32_t min_gap =
        (zone == ProximityZone::kCritical) ? 350 : twatch_config::kProxBeepCooldownMs;
    if ((now_ms - last_beep_ms_) < min_gap) {
        return;
    }
    last_beep_ms_ = now_ms;

    if (zone == ProximityZone::kCritical) {
        playTone(1320.0f, 90, 0.55f);
        delay(35);
        playTone(1760.0f, 90, 0.55f);
    } else if (zone == ProximityZone::kNear) {
        playTone(980.0f, 80, 0.40f);
    } else {
        playTone(660.0f, 55, 0.30f);
    }
}

void AudioFeedback::playFallEmergencyAlarm(const volatile bool* cancel_flag) {
    if (!ready_) {
        return;
    }
    for (int i = 0; i < 3; ++i) {
        if (cancel_flag && *cancel_flag) return;
        playTone(1400.0f, 140, 0.65f);
        if (cancel_flag && *cancel_flag) return;
        playTone(950.0f, 140, 0.65f);
    }
    if (cancel_flag && *cancel_flag) return;
    speak("emergency, fall detected");
}

void AudioFeedback::playLowBatteryAlarm() {
    if (!ready_) {
        return;
    }
    playTone(880.0f, 110, 0.45f);
    delay(40);
    playTone(520.0f, 160, 0.45f);
    speak("low battery");
}

void AudioFeedback::playTone(float freq_hz, uint16_t duration_ms, float amplitude) {
    if (!i2s_out_) {
        return;
    }
    i2s_out_->SetRate(kToneSampleRate);
    i2s_out_->SetBitsPerSample(16);
    i2s_out_->SetChannels(2);
    i2s_out_->begin();

    const uint32_t total_samples = (kToneSampleRate * duration_ms) / 1000U;
    const float phase_step = (kTwoPi * freq_hz) / static_cast<float>(kToneSampleRate);
    float phase = 0.0f;

    for (uint32_t n = 0; n < total_samples; ++n) {
        const int16_t s = static_cast<int16_t>(sinf(phase) * amplitude * 32767.0f);
        int16_t stereo[2] = {s, s};
        while (!i2s_out_->ConsumeSample(stereo)) {
            delay(1);
        }
        phase += phase_step;
        if (phase >= kTwoPi) {
            phase -= kTwoPi;
        }
    }

    // Flush a brief silence tail to prevent speaker click
    int16_t silence[2] = {0, 0};
    for (int i = 0; i < 128; ++i) {
        i2s_out_->ConsumeSample(silence);
    }
    i2s_out_->stop();
}

}  // namespace haptic

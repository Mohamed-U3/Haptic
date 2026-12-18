/**
 * @file main.cpp
 * @brief Arduino entry point for the Haptic ESP32-S3 N16R8 headset hub.
 */

#include <Arduino.h>

#include "haptic_hub.h"

namespace {
haptic::HapticHub g_hub;
}  // namespace

void setup() {
    Serial.begin(115200);
    delay(250);
    g_hub.begin();
}

void loop() {
    g_hub.tick();
}

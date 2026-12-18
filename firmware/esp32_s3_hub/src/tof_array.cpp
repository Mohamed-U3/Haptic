/**
 * @file tof_array.cpp
 * @brief Implementation of 3x VL53L1X Time-of-Flight sensor array with XSHUT address assignment.
 */

#include "tof_array.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"
#include "pins.h"

namespace haptic {

namespace {

constexpr int kXshutPins[kTofSensorCount] = {
    pins::kTofLeftXshut,
    pins::kTofCenterXshut,
    pins::kTofRightXshut,
};

constexpr uint8_t kTargetAddrs[kTofSensorCount] = {
    config::kTofLeftI2cAddr,
    config::kTofCenterI2cAddr,
    config::kTofRightI2cAddr,
};

constexpr const char* kSensorNames[kTofSensorCount] = {"Left", "Center", "Right"};

}  // namespace

uint8_t TofArray::begin() {
    // Hold all 3 sensors in hardware reset so they do not collide at default 0x29.
    for (uint8_t i = 0; i < kTofSensorCount; ++i) {
        pinMode(kXshutPins[i], OUTPUT);
        digitalWrite(kXshutPins[i], LOW);
        online_[i] = false;
        filtered_mm_[i] = kDistanceInvalidMm;
    }
    delay(20);

    uint8_t initialized_count = 0;
    for (uint8_t i = 0; i < kTofSensorCount; ++i) {
        digitalWrite(kXshutPins[i], HIGH);
        delay(20);

        sensors_[i].setBus(&Wire);
        sensors_[i].setTimeout(150);
        if (sensors_[i].init()) {
            sensors_[i].setAddress(kTargetAddrs[i]);
            sensors_[i].setDistanceMode(VL53L1X::Long);
            sensors_[i].setMeasurementTimingBudget(50000);  // 50 ms budget
            sensors_[i].startContinuous(50);
            online_[i] = true;
            ++initialized_count;
            Serial.printf("[ToF] %s VL53L1X online at 0x%02X\n", kSensorNames[i], kTargetAddrs[i]);
        } else {
            Serial.printf("[ToF] WARNING: %s VL53L1X failed to initialize!\n", kSensorNames[i]);
        }
    }
    return initialized_count;
}

void TofArray::poll() {
    for (uint8_t i = 0; i < kTofSensorCount; ++i) {
        if (!online_[i]) {
            filtered_mm_[i] = kDistanceInvalidMm;
            continue;
        }
        if (!sensors_[i].dataReady()) {
            continue;
        }

        uint16_t raw_mm = sensors_[i].read(false);
        if (sensors_[i].timeoutOccurred() ||
            sensors_[i].ranging_data.range_status != VL53L1X::RangeValid ||
            raw_mm == 0) {
            raw_mm = kDistanceInvalidMm;
        }

        history_[i][history_idx_[i]] = raw_mm;
        history_idx_[i] = (history_idx_[i] + 1) % kFilterWindow;

        filtered_mm_[i] = median3(history_[i][0], history_[i][1], history_[i][2]);
    }
}

void TofArray::getDistances(uint16_t out_mm[kTofSensorCount]) const {
    for (uint8_t i = 0; i < kTofSensorCount; ++i) {
        out_mm[i] = filtered_mm_[i];
    }
}

ProximitySummary TofArray::getSummary() const {
    return summarizeProximity(filtered_mm_);
}

bool TofArray::isOnline(uint8_t index) const {
    return (index < kTofSensorCount) ? online_[index] : false;
}

uint16_t TofArray::median3(uint16_t a, uint16_t b, uint16_t c) const {
    if ((a <= b && b <= c) || (c <= b && b <= a)) {
        return b;
    }
    if ((b <= a && a <= c) || (c <= a && a <= b)) {
        return a;
    }
    return c;
}

}  // namespace haptic

/**
 * @file tof_array.h
 * @brief Driver managing 3x VL53L1X I2C Time-of-Flight sensors via XSHUT address assignment.
 */

#ifndef HAPTIC_TOF_ARRAY_H
#define HAPTIC_TOF_ARRAY_H

#include <VL53L1X.h>
#include <stdint.h>

#include "haptic_protocol.h"
#include "proximity_logic.h"

namespace haptic {

/**
 * @brief Manages Left, Center, and Right VL53L1X sensors sharing one I2C bus.
 */
class TofArray {
public:
    /**
     * @brief Resets all 3 sensors via XSHUT, assigns unique I2C addresses (0x30..0x32),
     *        and starts continuous ranging.
     * @return Number of sensors successfully initialized (0..3).
     */
    uint8_t begin();

    /**
     * @brief Polls all online ToF sensors and updates filtered distance readings.
     */
    void poll();

    /**
     * @brief Copies the latest filtered [Left, Center, Right] distances in millimeters.
     * @param out_mm Output array of length kTofSensorCount.
     */
    void getDistances(uint16_t out_mm[kTofSensorCount]) const;

    /**
     * @brief Computes the most urgent proximity summary across all 3 sensors.
     * @return ProximitySummary struct.
     */
    ProximitySummary getSummary() const;

    /**
     * @brief Checks whether a specific sensor initialized cleanly.
     * @param index Sensor index (0=Left, 1=Center, 2=Right).
     * @return true if online.
     */
    bool isOnline(uint8_t index) const;

private:
    static constexpr uint8_t kFilterWindow = 3;

    uint16_t median3(uint16_t a, uint16_t b, uint16_t c) const;

    VL53L1X sensors_[kTofSensorCount];
    bool online_[kTofSensorCount] = {false, false, false};
    uint16_t history_[kTofSensorCount][kFilterWindow] = {
        {kDistanceInvalidMm, kDistanceInvalidMm, kDistanceInvalidMm},
        {kDistanceInvalidMm, kDistanceInvalidMm, kDistanceInvalidMm},
        {kDistanceInvalidMm, kDistanceInvalidMm, kDistanceInvalidMm},
    };
    uint8_t history_idx_[kTofSensorCount] = {0, 0, 0};
    uint16_t filtered_mm_[kTofSensorCount] = {
        kDistanceInvalidMm, kDistanceInvalidMm, kDistanceInvalidMm};
};

}  // namespace haptic

#endif  // HAPTIC_TOF_ARRAY_H

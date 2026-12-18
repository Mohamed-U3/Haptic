/**
 * @file pins.h
 * @brief GPIO pin assignments for the ESP32-S3 N16R8 headset hub.
 *
 * Avoids strapping pins (GPIO0, GPIO3, GPIO45, GPIO46) and OPI PSRAM pins (GPIO35-37).
 */

#ifndef HAPTIC_S3_PINS_H
#define HAPTIC_S3_PINS_H

#include <stdint.h>

namespace haptic::pins {

/** @brief Shared I2C bus SDA pin (3x VL53L0X + MPU6050). */
constexpr int kI2cSda = 8;

/** @brief Shared I2C bus SCL pin (3x VL53L0X + MPU6050). */
constexpr int kI2cScl = 9;

/** @brief VL53L0X Left sensor XSHUT pin (reassigned to 0x30). */
constexpr int kTofLeftXshut = 4;

/** @brief VL53L0X Center sensor XSHUT pin (reassigned to 0x31). */
constexpr int kTofCenterXshut = 5;

/** @brief VL53L0X Right sensor XSHUT pin (reassigned to 0x32). */
constexpr int kTofRightXshut = 6;

/** @brief Optional MPU6050 interrupt pin. */
constexpr int kMpuInt = 7;

/** @brief UART1 TX pin to ESP32-CAM RX. */
constexpr int kCamUartTx = 17;

/** @brief UART1 RX pin from ESP32-CAM TX. */
constexpr int kCamUartRx = 18;

}  // namespace haptic::pins

#endif  // HAPTIC_S3_PINS_H

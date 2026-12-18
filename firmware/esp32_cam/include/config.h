/**
 * @file config.h
 * @brief Hardware pinout (AI-Thinker ESP32-CAM) and UART link settings.
 */

#ifndef HAPTIC_CAM_CONFIG_H
#define HAPTIC_CAM_CONFIG_H

#include <stdint.h>

namespace haptic::cam_config {

// --- AI-Thinker ESP32-CAM OV2640 Pin Map ---
constexpr int kPinPwdn = 32;
constexpr int kPinReset = -1;
constexpr int kPinXclk = 0;
constexpr int kPinSiod = 26;
constexpr int kPinSioc = 27;
constexpr int kPinY9 = 35;
constexpr int kPinY8 = 34;
constexpr int kPinY7 = 39;
constexpr int kPinY6 = 36;
constexpr int kPinY5 = 21;
constexpr int kPinY4 = 19;
constexpr int kPinY3 = 18;
constexpr int kPinY2 = 5;
constexpr int kPinVsync = 25;
constexpr int kPinHref = 23;
constexpr int kPinPclk = 22;

// --- UART Link to ESP32-S3 Hub ---
// Uses UART2 on spare GPIOs (14/15) so UART0 remains free for flashing/debug logs.
constexpr int kS3UartTxPin = 14;
constexpr int kS3UartRxPin = 15;
constexpr uint32_t kS3UartBaud = 115200;

// --- Inference Loop Timing ---
constexpr uint32_t kInferenceIntervalMs = 500;

// --- Onboard Flash LED (AI-Thinker ESP32-CAM) ---
constexpr int kPinFlashLed = 4;

// --- Live Preview Wi-Fi Access Point (cam_stream_test branch) ---
constexpr const char* kPreviewApSsid = "Haptic-CAM";
constexpr const char* kPreviewApPass = "12345678";

}  // namespace haptic::cam_config

#endif  // HAPTIC_CAM_CONFIG_H

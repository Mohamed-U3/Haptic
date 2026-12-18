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

// --- Object Detection Mode ---
// Set to 1 after placing your exported Edge Impulse Arduino library in firmware/esp32_cam/lib/
#ifndef HAPTIC_CAM_USE_EDGE_IMPULSE
#define HAPTIC_CAM_USE_EDGE_IMPULSE 0
#endif

// When HAPTIC_CAM_USE_EDGE_IMPULSE is 0, set to 1 to cycle realistic mock detections
// every 2.5 s so you can test the ESP32-CAM -> UART -> ESP32-S3 -> HapticTester.exe link.
#ifndef HAPTIC_CAM_MOCK_TEST
#define HAPTIC_CAM_MOCK_TEST 1
#endif

constexpr uint32_t kMockEmitIntervalMs = 2500;
constexpr uint8_t kMinDetectionConfidencePct = 60;

}  // namespace haptic::cam_config

#endif  // HAPTIC_CAM_CONFIG_H

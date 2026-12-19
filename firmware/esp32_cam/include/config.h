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
constexpr uint32_t kInferenceIntervalMs = 250;

// --- Object Detection Mode ---
// 0 = Built-in ESP-DL Offline Person (CNN) + Motion Obstacle Detector (default, 100% offline)
// 1 = Edge Impulse FOMO TinyML (after placing exported library in firmware/esp32_cam/lib/)
// 2 = Mock UART Test Mode (cycles simulated objects every 2.5s)
#ifndef HAPTIC_CAM_DETECTOR_MODE
#define HAPTIC_CAM_DETECTOR_MODE 0
#endif

#if HAPTIC_CAM_DETECTOR_MODE == 1
#define HAPTIC_CAM_USE_EDGE_IMPULSE 1
#else
#define HAPTIC_CAM_USE_EDGE_IMPULSE 0
#endif

constexpr uint32_t kMockEmitIntervalMs = 2500;
constexpr uint8_t kMinDetectionConfidencePct = 60;

// --- Onboard Flash LED & Live Wi-Fi Detection Inspector ---
constexpr int kPinFlashLed = 4;

// Set to 1 to broadcast a Wi-Fi AP ("Haptic-CAM" / "12345678") and stream live
// annotated video + detection telemetry at http://192.168.4.1/ while running detection.
// Set to 0 for headless battery-saving headset operation.
#ifndef HAPTIC_CAM_WEB_DEBUG
#define HAPTIC_CAM_WEB_DEBUG 1
#endif

constexpr const char* kDebugApSsid = "Haptic-CAM";
constexpr const char* kDebugApPass = "12345678";

}  // namespace haptic::cam_config

#endif  // HAPTIC_CAM_CONFIG_H

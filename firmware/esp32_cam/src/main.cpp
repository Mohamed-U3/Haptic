/**
 * @file main.cpp
 * @brief Arduino entry point for the Haptic ESP32-CAM vision node.
 */

#include <Arduino.h>
#include <esp_camera.h>

#include "cam_debug_web.h"
#include "config.h"
#include "detector.h"
#include "edge_impulse_detector.h"
#include "espdl_detector.h"
#include "haptic_protocol.h"
#include "s3_uart_link.h"

namespace {

#if HAPTIC_CAM_DETECTOR_MODE == 0
haptic::EspDlPersonMotionDetector g_detector;
#elif HAPTIC_CAM_DETECTOR_MODE == 1
haptic::EdgeImpulseFomoDetector g_detector;
#else
haptic::StubObjectDetector g_detector(true);
#endif

haptic::S3UartLink g_s3_link;
#if HAPTIC_CAM_WEB_DEBUG
haptic::CamDebugWeb g_web_debug;
#endif
bool g_camera_ready = false;
uint32_t g_last_capture_ms = 0;
uint32_t g_frame_count = 0;

bool initCamera() {
    camera_config_t cfg{};
    cfg.ledc_channel = LEDC_CHANNEL_0;
    cfg.ledc_timer = LEDC_TIMER_0;
    cfg.pin_d0 = haptic::cam_config::kPinY2;
    cfg.pin_d1 = haptic::cam_config::kPinY3;
    cfg.pin_d2 = haptic::cam_config::kPinY4;
    cfg.pin_d3 = haptic::cam_config::kPinY5;
    cfg.pin_d4 = haptic::cam_config::kPinY6;
    cfg.pin_d5 = haptic::cam_config::kPinY7;
    cfg.pin_d6 = haptic::cam_config::kPinY8;
    cfg.pin_d7 = haptic::cam_config::kPinY9;
    cfg.pin_xclk = haptic::cam_config::kPinXclk;
    cfg.pin_pclk = haptic::cam_config::kPinPclk;
    cfg.pin_vsync = haptic::cam_config::kPinVsync;
    cfg.pin_href = haptic::cam_config::kPinHref;
    cfg.pin_sccb_sda = haptic::cam_config::kPinSiod;
    cfg.pin_sccb_scl = haptic::cam_config::kPinSioc;
    cfg.pin_pwdn = haptic::cam_config::kPinPwdn;
    cfg.pin_reset = haptic::cam_config::kPinReset;
    cfg.xclk_freq_hz = 20000000;
    cfg.pixel_format = PIXFORMAT_RGB565;
    cfg.frame_size = FRAMESIZE_240X240;
    cfg.jpeg_quality = 12;
    cfg.fb_count = psramFound() ? 2 : 1;

    const esp_err_t err = esp_camera_init(&cfg);
    if (err != ESP_OK) {
        Serial.printf("[CAM] Camera init failed (0x%x)\n", err);
        return false;
    }
    Serial.printf("[CAM] OV2640 initialized (RGB565 240x240, PSRAM=%s).\n",
                  psramFound() ? "YES" : "NO");
    return true;
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(250);
    Serial.println("\n=== Haptic ESP32-CAM Vision Node Boot ===");

    g_s3_link.begin();
    g_camera_ready = initCamera();
    g_detector.begin();
#if HAPTIC_CAM_WEB_DEBUG
    g_web_debug.begin();
#endif

#if HAPTIC_CAM_DETECTOR_MODE == 0
    Serial.println("[CAM] Mode: ESP-DL Offline Person (CNN) + Motion Obstacle Detector");
#elif HAPTIC_CAM_DETECTOR_MODE == 1
    Serial.println("[CAM] Mode: Edge Impulse FOMO TinyML (offline object detection)");
#else
    Serial.println("[CAM] Mode: MOCK TEST (simulated detections every 2.5s)");
#endif
}

void loop() {
    const uint32_t now = millis();
    if (!g_camera_ready || (now - g_last_capture_ms) < haptic::cam_config::kInferenceIntervalMs) {
        return;
    }
    g_last_capture_ms = now;

    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("[CAM] Frame capture failed.");
        return;
    }
    ++g_frame_count;

    const uint32_t t0 = millis();
    const haptic::DetectionResult result = g_detector.detect(fb);
    const uint32_t infer_ms = millis() - t0;

    bool sent = false;
    if (result.found) {
        haptic::CamDetectionPacket pkt{};
        pkt.version = haptic::kProtocolVersion;
        pkt.object = result.object;
        pkt.confidence_pct = result.confidence_pct;
        pkt.bbox_center_x = result.bbox_center_x;
        pkt.timestamp_ms = now;

        sent = g_s3_link.sendDetection(pkt);
        const char* dir_str = (result.bbox_center_x < 85)    ? "left"
                              : (result.bbox_center_x > 170) ? "right"
                                                             : "center";
        Serial.printf("[CAM -> S3] Frame #%lu | %s (%u%%) on %s (x=%u) | infer=%lu ms | UART=%s\n",
                      static_cast<unsigned long>(g_frame_count),
                      haptic::objectClassToString(result.object),
                      static_cast<unsigned>(result.confidence_pct),
                      dir_str,
                      static_cast<unsigned>(result.bbox_center_x),
                      static_cast<unsigned long>(infer_ms),
                      sent ? "OK" : "FAIL");
    }

#if HAPTIC_CAM_WEB_DEBUG
    g_web_debug.publishFrame(fb, result, infer_ms, g_frame_count, sent);
#endif
    esp_camera_fb_return(fb);
}

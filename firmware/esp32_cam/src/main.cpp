/**
 * @file main.cpp
 * @brief Arduino entry point for the Haptic ESP32-CAM (cam_stream_test live preview mode).
 */

#include <Arduino.h>
#include <esp_camera.h>

#include "cam_stream_server.h"
#include "config.h"
#include "s3_uart_link.h"

namespace {

haptic::S3UartLink g_s3_link;
haptic::CamStreamServer g_stream_server;
bool g_camera_ready = false;

bool initCameraForStream() {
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
    cfg.pixel_format = PIXFORMAT_JPEG;
    cfg.frame_size = psramFound() ? FRAMESIZE_VGA : FRAMESIZE_QVGA;
    cfg.jpeg_quality = psramFound() ? 12 : 16;
    cfg.fb_count = psramFound() ? 2 : 1;

    const esp_err_t err = esp_camera_init(&cfg);
    if (err != ESP_OK) {
        Serial.printf("[CAM] Camera init failed (0x%x)\n", err);
        return false;
    }
    Serial.printf("[CAM] OV2640 initialized (JPEG %s, PSRAM=%s).\n",
                  psramFound() ? "VGA 640x480" : "QVGA 320x240",
                  psramFound() ? "YES" : "NO");
    return true;
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(250);
    Serial.println("\n=== Haptic ESP32-CAM Live Preview Mode (cam_stream_test) ===");

    g_s3_link.begin();
    g_camera_ready = initCameraForStream();
    if (g_camera_ready) {
        g_stream_server.begin();
    }
}

void loop() {
    delay(100);
}

/**
 * @file cam_debug_web.h
 * @brief Live Wi-Fi AP web dashboard streaming annotated detections and JSON telemetry.
 *
 * Runs UI/JSON/Flash endpoints on port 80 and MJPEG video stream on port 81 so
 * controls and live telemetry never block the camera stream.
 */

#ifndef HAPTIC_CAM_DEBUG_WEB_H
#define HAPTIC_CAM_DEBUG_WEB_H

#include <esp_camera.h>
#include <stdint.h>

#include "detector.h"

namespace haptic {

/**
 * @brief Hosts a Wi-Fi Access Point ("Haptic-CAM") showing live bounding-box video
 *        and real-time detection/inference/UART status in any browser.
 */
class CamDebugWeb {
public:
    /**
     * @brief Starts the Wi-Fi SoftAP and HTTP servers (port 80 UI/JSON, port 81 MJPEG).
     * @return true if both servers started cleanly.
     */
    bool begin();

    /**
     * @brief Publishes the latest camera frame and detection result to the web dashboard.
     *
     * Draws Left/Center/Right guides and bounding box directly onto the RGB565 frame
     * and encodes JPEG only when a browser is actively viewing /stream.
     *
     * @param fb Captured RGB565 camera frame buffer (annotated in-place before return).
     * @param result Detection result for this frame.
     * @param infer_ms Inference duration in milliseconds.
     * @param frame_num Monotonic frame counter.
     * @param uart_ok True if the UART packet to ESP32-S3 was sent.
     */
    void publishFrame(camera_fb_t* fb, const DetectionResult& result,
                      uint32_t infer_ms, uint32_t frame_num, bool uart_ok);
};

}  // namespace haptic

#endif  // HAPTIC_CAM_DEBUG_WEB_H

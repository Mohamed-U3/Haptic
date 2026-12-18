/**
 * @file detector.h
 * @brief Modular object detection interface for TinyML (Edge Impulse / ESP-DL) integration.
 */

#ifndef HAPTIC_CAM_DETECTOR_H
#define HAPTIC_CAM_DETECTOR_H

#include <esp_camera.h>
#include <stdint.h>

#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Result returned by an object detector implementation.
 */
struct DetectionResult {
    bool found = false;
    ObjectClass object = ObjectClass::kUnknown;
    uint8_t confidence_pct = 0;
    uint8_t bbox_center_x = 128;
};

/**
 * @brief Abstract interface for on-device object detection models.
 */
class IObjectDetector {
public:
    virtual ~IObjectDetector() = default;

    /**
     * @brief Initializes the underlying ML runtime/model.
     * @return true on success.
     */
    virtual bool begin() = 0;

    /**
     * @brief Runs inference on a captured camera frame buffer.
     * @param fb Pointer to an ESP32 camera frame buffer.
     * @return DetectionResult describing the top detected object (if any).
     */
    virtual DetectionResult detect(const camera_fb_t* fb) = 0;
};

/**
 * @brief Placeholder stub detector used before a trained TinyML model is deployed.
 */
class StubObjectDetector final : public IObjectDetector {
public:
    bool begin() override { return true; }

    DetectionResult detect(const camera_fb_t* fb) override {
        DetectionResult res{};
        if (!fb || fb->len == 0) {
            return res;
        }
        // Phase 2: Replace with Edge Impulse / ESP-DL inference on fb->buf.
        res.found = false;
        return res;
    }
};

}  // namespace haptic

#endif  // HAPTIC_CAM_DETECTOR_H

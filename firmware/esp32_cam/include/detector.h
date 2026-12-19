/**
 * @file detector.h
 * @brief Modular object detection interface, label mapper, and stub/mock detector.
 */

#ifndef HAPTIC_CAM_DETECTOR_H
#define HAPTIC_CAM_DETECTOR_H

#include <esp_camera.h>
#include <stdint.h>
#include <string.h>

#include "config.h"
#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Result returned by an object detector implementation.
 */
struct DetectionResult {
    bool found = false;
    ObjectClass object = ObjectClass::kUnknown;
    uint8_t confidence_pct = 0;
    uint8_t bbox_center_x = 128;  ///< Normalized 0 (left) .. 128 (center) .. 255 (right).
    bool has_box = false;         ///< True if pixel bounding box coordinates below are valid.
    int16_t box_x1 = 0;
    int16_t box_y1 = 0;
    int16_t box_x2 = 0;
    int16_t box_y2 = 0;
};

/**
 * @brief Maps an Edge Impulse / TinyML class label string to haptic::ObjectClass.
 * @param label Null-terminated class name from the model.
 * @return Matching ObjectClass enum value.
 */
inline ObjectClass labelToObjectClass(const char* label) {
    if (!label) {
        return ObjectClass::kUnknown;
    }
    if (strcmp(label, "person") == 0)  return ObjectClass::kPerson;
    if (strcmp(label, "car") == 0)     return ObjectClass::kCar;
    if (strcmp(label, "bicycle") == 0) return ObjectClass::kBicycle;
    if (strcmp(label, "stairs") == 0)  return ObjectClass::kStairs;
    if (strcmp(label, "door") == 0)    return ObjectClass::kDoor;
    if (strcmp(label, "chair") == 0)   return ObjectClass::kChair;
    if (strcmp(label, "table") == 0)   return ObjectClass::kTable;
    if (strcmp(label, "wall") == 0)    return ObjectClass::kWall;
    return ObjectClass::kObstacle;
}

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
 * @brief Stub detector with optional mock-cycling mode for testing the S3 UART pipeline.
 */
class StubObjectDetector final : public IObjectDetector {
public:
    explicit StubObjectDetector(bool mock_enabled = false) : mock_enabled_(mock_enabled) {}

    bool begin() override { return true; }

    DetectionResult detect(const camera_fb_t* fb) override {
        DetectionResult res{};
        if (!fb || fb->len == 0 || !mock_enabled_) {
            return res;
        }

        // Emit one simulated detection every ~5 inference ticks (2.5 s at 500 ms interval).
        ++tick_count_;
        if ((tick_count_ % 5) != 0) {
            return res;
        }

        static constexpr ObjectClass kCycleObjs[] = {
            ObjectClass::kPerson, ObjectClass::kChair, ObjectClass::kStairs,
            ObjectClass::kDoor,   ObjectClass::kCar,
        };
        static constexpr uint8_t kCycleX[] = {40, 128, 215, 128, 60};
        constexpr size_t kCount = sizeof(kCycleObjs) / sizeof(kCycleObjs[0]);

        res.found = true;
        res.object = kCycleObjs[mock_idx_ % kCount];
        res.confidence_pct = 92;
        res.bbox_center_x = kCycleX[mock_idx_ % kCount];
        ++mock_idx_;
        return res;
    }

private:
    bool mock_enabled_ = false;
    uint32_t tick_count_ = 0;
    uint32_t mock_idx_ = 0;
};

}  // namespace haptic

#endif  // HAPTIC_CAM_DETECTOR_H

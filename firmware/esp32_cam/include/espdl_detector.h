/**
 * @file espdl_detector.h
 * @brief 100% offline ESP-DL human face/person CNN + 32x24 luma motion detector for ESP32-CAM.
 *
 * Uses Espressif's built-in HumanFaceDetectMSR01 quantized neural network on RGB565 frames
 * to detect people with directional localization (Left / Center / Right), and falls back
 * to a fast 32x24 frame-difference motion detector for moving obstacles when no person is seen.
 */

#ifndef HAPTIC_ESPDL_DETECTOR_H
#define HAPTIC_ESPDL_DETECTOR_H

#include <stdint.h>

#include "detector.h"

class HumanFaceDetectMSR01;

namespace haptic {

/**
 * @brief Built-in offline person (CNN) + motion obstacle detector implementing IObjectDetector.
 */
class EspDlPersonMotionDetector final : public IObjectDetector {
public:
    EspDlPersonMotionDetector();
    ~EspDlPersonMotionDetector() override;

    bool begin() override;
    DetectionResult detect(const camera_fb_t* fb) override;

private:
    static constexpr int kGridW = 32;
    static constexpr int kGridH = 24;
    static constexpr int kGridSize = kGridW * kGridH;

    DetectionResult detectMotion(const camera_fb_t* fb);

    HumanFaceDetectMSR01* face_model_ = nullptr;
    uint8_t prev_luma_[kGridSize] = {};
    bool has_prev_luma_ = false;
};

}  // namespace haptic

#endif  // HAPTIC_ESPDL_DETECTOR_H

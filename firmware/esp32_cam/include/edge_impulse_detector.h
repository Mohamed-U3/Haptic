/**
 * @file edge_impulse_detector.h
 * @brief Edge Impulse FOMO TinyML adapter implementing haptic::IObjectDetector.
 *
 * To activate:
 * 1. Export your Edge Impulse FOMO project as an Arduino library (.zip).
 * 2. Extract it into firmware/esp32_cam/lib/
 * 3. Set HAPTIC_CAM_USE_EDGE_IMPULSE=1 in include/config.h (or build_flags)
 *    and update HAPTIC_EI_HEADER below to match your exported header filename.
 */

#ifndef HAPTIC_EDGE_IMPULSE_DETECTOR_H
#define HAPTIC_EDGE_IMPULSE_DETECTOR_H

#include "config.h"
#include "detector.h"

#ifndef HAPTIC_EI_HEADER
#define HAPTIC_EI_HEADER <haptic_inferencing.h>
#endif

namespace haptic {

/**
 * @brief Runs 100% offline Edge Impulse FOMO object detection on RGB565 OV2640 frames.
 */
class EdgeImpulseFomoDetector final : public IObjectDetector {
public:
    bool begin() override;
    DetectionResult detect(const camera_fb_t* fb) override;

private:
    bool initialized_ = false;
};

}  // namespace haptic

#endif  // HAPTIC_EDGE_IMPULSE_DETECTOR_H

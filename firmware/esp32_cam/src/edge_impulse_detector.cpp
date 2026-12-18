/**
 * @file edge_impulse_detector.cpp
 * @brief Implementation of the Edge Impulse FOMO TinyML detector for ESP32-CAM.
 */

#include "edge_impulse_detector.h"

#include <Arduino.h>

#if HAPTIC_CAM_USE_EDGE_IMPULSE
#include HAPTIC_EI_HEADER
#endif

namespace haptic {

#if HAPTIC_CAM_USE_EDGE_IMPULSE

namespace {

const camera_fb_t* g_active_fb = nullptr;

// Converts nearest-neighbor sampled RGB565 pixels from QVGA (320x240) to the
// packed 0x00RRGGBB float format expected by Edge Impulse FOMO classifiers.
int rgb565GetSignalData(size_t offset, size_t length, float* out_ptr) {
    if (!g_active_fb || !g_active_fb->buf) {
        return -1;
    }

    const size_t src_w = g_active_fb->width;
    const size_t src_h = g_active_fb->height;
    const size_t dst_w = EI_CLASSIFIER_INPUT_WIDTH;
    const size_t dst_h = EI_CLASSIFIER_INPUT_HEIGHT;
    const uint8_t* buf = g_active_fb->buf;

    for (size_t i = 0; i < length; ++i) {
        const size_t px = offset + i;
        const size_t dx = px % dst_w;
        const size_t dy = px / dst_w;
        const size_t sx = (dx * src_w) / dst_w;
        const size_t sy = (dy * src_h) / dst_h;
        const size_t sidx = (sy * src_w + sx) * 2;

        // OV2640 RGB565 is big-endian (high byte first)
        const uint16_t rgb565 = (static_cast<uint16_t>(buf[sidx]) << 8) | buf[sidx + 1];
        const uint32_t r = ((rgb565 >> 11) & 0x1F) << 3;
        const uint32_t g = ((rgb565 >> 5) & 0x3F) << 2;
        const uint32_t b = (rgb565 & 0x1F) << 3;
        out_ptr[i] = static_cast<float>((r << 16) | (g << 8) | b);
    }
    return 0;
}

}  // namespace

bool EdgeImpulseFomoDetector::begin() {
    initialized_ = true;
    Serial.printf("[TinyML] Edge Impulse FOMO ready (%dx%d input).\n",
                  EI_CLASSIFIER_INPUT_WIDTH, EI_CLASSIFIER_INPUT_HEIGHT);
    return true;
}

DetectionResult EdgeImpulseFomoDetector::detect(const camera_fb_t* fb) {
    DetectionResult best{};
    if (!initialized_ || !fb || fb->format != PIXFORMAT_RGB565) {
        return best;
    }

    g_active_fb = fb;
    ei::signal_t signal{};
    signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
    signal.get_data = &rgb565GetSignalData;

    ei_impulse_result_t result{};
    const EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);
    g_active_fb = nullptr;

    if (err != EI_IMPULSE_OK) {
        Serial.printf("[TinyML] Classifier error (%d)\n", static_cast<int>(err));
        return best;
    }

#if EI_CLASSIFIER_OBJECT_DETECTION == 1
    float best_val = static_cast<float>(cam_config::kMinDetectionConfidencePct) / 100.0f;
    for (uint32_t i = 0; i < result.bounding_boxes_count; ++i) {
        const auto& bb = result.bounding_boxes[i];
        if (bb.value >= best_val) {
            best_val = bb.value;
            best.found = true;
            best.object = labelToObjectClass(bb.label);
            best.confidence_pct = static_cast<uint8_t>(bb.value * 100.0f);
            const uint32_t cx = bb.x + (bb.width / 2);
            best.bbox_center_x = static_cast<uint8_t>(
                (cx * 255U) / static_cast<uint32_t>(EI_CLASSIFIER_INPUT_WIDTH));
        }
    }
#endif
    return best;
}

#else

bool EdgeImpulseFomoDetector::begin() {
    initialized_ = false;
    Serial.println("[TinyML] Edge Impulse disabled (HAPTIC_CAM_USE_EDGE_IMPULSE=0).");
    return false;
}

DetectionResult EdgeImpulseFomoDetector::detect(const camera_fb_t* /*fb*/) {
    return DetectionResult{};
}

#endif  // HAPTIC_CAM_USE_EDGE_IMPULSE

}  // namespace haptic

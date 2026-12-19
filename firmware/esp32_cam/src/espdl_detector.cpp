/**
 * @file espdl_detector.cpp
 * @brief Implementation of built-in ESP-DL HumanFaceDetectMSR01 CNN + 32x24 motion detector.
 */

#include "espdl_detector.h"

#include <Arduino.h>
#include <stdlib.h>

#include <list>
#include <vector>

#include "human_face_detect_msr01.hpp"

namespace haptic {

namespace {

// Motion detection tuning on 32x24 downsampled luma grid
constexpr int kPixelDiffThreshold = 28;   ///< Per-cell brightness delta (0..255) to count as moving.
constexpr int kMinMovingCells = 28;       ///< Min cells moving (~3.6% of frame) to trigger alert.
constexpr int kMaxMovingCells = 520;      ///< Ignore >68% frame change (likely head rotation / lighting shift).

}  // namespace

EspDlPersonMotionDetector::EspDlPersonMotionDetector() = default;

EspDlPersonMotionDetector::~EspDlPersonMotionDetector() {
    delete face_model_;
    face_model_ = nullptr;
}

bool EspDlPersonMotionDetector::begin() {
    // Score threshold 0.35, NMS IoU 0.30, top 5 candidates, resize scale 0.30 (fast on ESP32)
    face_model_ = new HumanFaceDetectMSR01(0.35F, 0.30F, 5, 0.30F);
    has_prev_luma_ = false;
    Serial.println("[ESP-DL] Offline HumanFaceDetectMSR01 CNN + 32x24 Motion Detector ready.");
    return (face_model_ != nullptr);
}

DetectionResult EspDlPersonMotionDetector::detect(const camera_fb_t* fb) {
    DetectionResult best{};
    if (!fb || !fb->buf || fb->format != PIXFORMAT_RGB565 || fb->width == 0 || fb->height == 0) {
        return best;
    }

    // 1. Run ESP-DL Human Face / Person CNN directly on RGB565 buffer
    if (face_model_) {
        std::list<dl::detect::result_t>& results = face_model_->infer(
            reinterpret_cast<uint16_t*>(fb->buf),
            {static_cast<int>(fb->height), static_cast<int>(fb->width), 3});

        float best_score = 0.0f;
        for (const auto& r : results) {
            if (r.box.size() >= 4 && r.score > best_score) {
                best_score = r.score;
                const int x1 = r.box[0];
                const int x2 = r.box[2];
                const int cx = (x1 + x2) / 2;
                const int clamped_cx = (cx < 0) ? 0 : (cx > static_cast<int>(fb->width) ? static_cast<int>(fb->width) : cx);

                best.found = true;
                best.object = ObjectClass::kPerson;
                int conf = static_cast<int>(r.score * 100.0f);
                if (conf < 60) conf = 60;
                if (conf > 99) conf = 99;
                best.confidence_pct = static_cast<uint8_t>(conf);
                best.bbox_center_x = static_cast<uint8_t>((clamped_cx * 255) / static_cast<int>(fb->width));
                best.has_box = true;
                best.box_x1 = static_cast<int16_t>(r.box[0]);
                best.box_y1 = static_cast<int16_t>(r.box[1]);
                best.box_x2 = static_cast<int16_t>(r.box[2]);
                best.box_y2 = static_cast<int16_t>(r.box[3]);
            }
        }
    }

    // Always update motion baseline grid; if no person was detected, use motion result
    const DetectionResult motion = detectMotion(fb);
    if (best.found) {
        return best;
    }
    return motion;
}

DetectionResult EspDlPersonMotionDetector::detectMotion(const camera_fb_t* fb) {
    DetectionResult res{};
    const uint8_t* buf = fb->buf;
    const int w = static_cast<int>(fb->width);
    const int h = static_cast<int>(fb->height);

    int moving_cells = 0;
    int weighted_x_sum = 0;
    int min_gx = kGridW;
    int max_gx = 0;
    int min_gy = kGridH;
    int max_gy = 0;

    for (int gy = 0; gy < kGridH; ++gy) {
        const int sy = (gy * h) / kGridH;
        for (int gx = 0; gx < kGridW; ++gx) {
            const int sx = (gx * w) / kGridW;
            const int idx = (sy * w + sx) * 2;

            // OV2640 RGB565 big-endian -> approximate luma (0..255)
            const uint16_t rgb565 = (static_cast<uint16_t>(buf[idx]) << 8) | buf[idx + 1];
            const uint8_t r = static_cast<uint8_t>(((rgb565 >> 11) & 0x1F) << 3);
            const uint8_t g = static_cast<uint8_t>(((rgb565 >> 5) & 0x3F) << 2);
            const uint8_t b = static_cast<uint8_t>((rgb565 & 0x1F) << 3);
            const uint8_t luma = static_cast<uint8_t>((r + g + g + b) >> 2);

            const int cell = gy * kGridW + gx;
            if (has_prev_luma_) {
                const int diff = abs(static_cast<int>(luma) - static_cast<int>(prev_luma_[cell]));
                if (diff >= kPixelDiffThreshold) {
                    ++moving_cells;
                    weighted_x_sum += gx;
                    if (gx < min_gx) min_gx = gx;
                    if (gx > max_gx) max_gx = gx;
                    if (gy < min_gy) min_gy = gy;
                    if (gy > max_gy) max_gy = gy;
                }
            }
            prev_luma_[cell] = luma;
        }
    }
    has_prev_luma_ = true;

    if (moving_cells >= kMinMovingCells && moving_cells <= kMaxMovingCells) {
        res.found = true;
        res.object = ObjectClass::kObstacle;
        const int avg_gx = weighted_x_sum / moving_cells;
        res.bbox_center_x = static_cast<uint8_t>((avg_gx * 255) / (kGridW - 1));
        int conf = 60 + (moving_cells * 35) / 180;
        if (conf > 95) conf = 95;
        res.confidence_pct = static_cast<uint8_t>(conf);
        res.has_box = true;
        res.box_x1 = static_cast<int16_t>((min_gx * w) / kGridW);
        res.box_y1 = static_cast<int16_t>((min_gy * h) / kGridH);
        res.box_x2 = static_cast<int16_t>(((max_gx + 1) * w) / kGridW);
        res.box_y2 = static_cast<int16_t>(((max_gy + 1) * h) / kGridH);
    }
    return res;
}

}  // namespace haptic

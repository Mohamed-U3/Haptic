/**
 * @file test_main.cpp
 * @brief Native Unity unit tests for Haptic core logic (framing, proximity, fall detection).
 */

#include <unity.h>

#include "fall_logic.h"
#include "haptic_framing.h"
#include "haptic_protocol.h"
#include "proximity_logic.h"

using namespace haptic;

void setUp() {}
void tearDown() {}

void test_frame_encode_decode_roundtrip() {
    CamDetectionPacket tx{};
    tx.version = kProtocolVersion;
    tx.object = ObjectClass::kPerson;
    tx.confidence_pct = 92;
    tx.bbox_center_x = 128;
    tx.timestamp_ms = 123456;

    uint8_t buf[32] = {};
    const size_t len = encodeFrame(reinterpret_cast<const uint8_t*>(&tx), sizeof(tx), buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT32(sizeof(tx) + kFrameOverhead, len);

    FrameDecoder decoder;
    bool decoded = false;
    // Feed leading noise bytes before valid frame
    TEST_ASSERT_FALSE(decoder.feed(0x00));
    TEST_ASSERT_FALSE(decoder.feed(0xFF));
    for (size_t i = 0; i < len; ++i) {
        decoded = decoder.feed(buf[i]);
    }
    TEST_ASSERT_TRUE(decoded);
    TEST_ASSERT_EQUAL_UINT32(sizeof(tx), decoder.payloadLength());

    CamDetectionPacket rx{};
    memcpy(&rx, decoder.payload(), sizeof(rx));
    TEST_ASSERT_EQUAL_UINT8(tx.version, rx.version);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(tx.object), static_cast<uint8_t>(rx.object));
    TEST_ASSERT_EQUAL_UINT8(tx.confidence_pct, rx.confidence_pct);
    TEST_ASSERT_EQUAL_UINT32(tx.timestamp_ms, rx.timestamp_ms);
}

void test_frame_rejects_corrupted_crc() {
    uint8_t payload[4] = {1, 2, 3, 4};
    uint8_t buf[16] = {};
    const size_t len = encodeFrame(payload, sizeof(payload), buf, sizeof(buf));
    TEST_ASSERT_GREATER_THAN_UINT32(0, len);

    // Flip one bit in payload
    buf[4] ^= 0x01;

    FrameDecoder decoder;
    bool decoded = false;
    for (size_t i = 0; i < len; ++i) {
        decoded = decoder.feed(buf[i]);
    }
    TEST_ASSERT_FALSE(decoded);
}

void test_proximity_classification_boundaries() {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProximityZone::kCritical),
                          static_cast<int>(classifyProximity(200)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProximityZone::kCritical),
                          static_cast<int>(classifyProximity(400)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProximityZone::kNear),
                          static_cast<int>(classifyProximity(800)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProximityZone::kMedium),
                          static_cast<int>(classifyProximity(1200)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProximityZone::kFar),
                          static_cast<int>(classifyProximity(1800)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProximityZone::kClear),
                          static_cast<int>(classifyProximity(2500)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProximityZone::kClear),
                          static_cast<int>(classifyProximity(kDistanceInvalidMm)));
}

void test_proximity_summary_selects_closest_sensor() {
    const uint16_t readings[kTofSensorCount] = {1500, 900, 350};
    const ProximitySummary summary = summarizeProximity(readings);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DirectionZone::kRight),
                          static_cast<int>(summary.nearest_direction));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProximityZone::kCritical),
                          static_cast<int>(summary.worst_zone));
    TEST_ASSERT_EQUAL_UINT16(350, summary.nearest_distance_mm);
}

void test_fall_detector_confirms_fall_sequence() {
    FallDetectorLogic detector;
    detector.reset();

    // 1. Normal walking (~1g)
    ImuSample normal{0.0f, 0.0f, 1.0f, 0.1f, 0.1f, 0.0f};
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FallState::kNormal),
                          static_cast<int>(detector.update(normal, 1000)));

    // 2. Free-fall (< 0.45g)
    ImuSample free_fall{0.05f, 0.05f, 0.10f, 0.2f, 0.2f, 0.1f};
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FallState::kFreeFall),
                          static_cast<int>(detector.update(free_fall, 1100)));

    // 3. Hard impact (> 2.8g)
    ImuSample impact{2.5f, 2.0f, 1.5f, 2.0f, 1.0f, 0.5f};
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FallState::kImpactDetected),
                          static_cast<int>(detector.update(impact, 1300)));

    // 4. Post-impact stillness for >= 1500 ms
    ImuSample still{0.0f, 1.0f, 0.0f, 0.05f, 0.05f, 0.02f};
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FallState::kImpactDetected),
                          static_cast<int>(detector.update(still, 1400)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FallState::kImpactDetected),
                          static_cast<int>(detector.update(still, 2500)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FallState::kFallConfirmed),
                          static_cast<int>(detector.update(still, 3000)));
}

void test_fall_detector_ignores_active_movement_after_bump() {
    FallDetectorLogic detector;
    detector.reset();

    // Sharp bump (> 2.8g) followed by continued walking (high gyro)
    ImuSample bump{3.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FallState::kImpactDetected),
                          static_cast<int>(detector.update(bump, 1000)));

    ImuSample active{0.0f, 0.0f, 1.0f, 1.2f, 0.8f, 0.4f};
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FallState::kImpactDetected),
                          static_cast<int>(detector.update(active, 2500)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FallState::kNormal),
                          static_cast<int>(detector.update(active, 4500)));
}

int main(int /*argc*/, char** /*argv*/) {
    UNITY_BEGIN();
    RUN_TEST(test_frame_encode_decode_roundtrip);
    RUN_TEST(test_frame_rejects_corrupted_crc);
    RUN_TEST(test_proximity_classification_boundaries);
    RUN_TEST(test_proximity_summary_selects_closest_sensor);
    RUN_TEST(test_fall_detector_confirms_fall_sequence);
    RUN_TEST(test_fall_detector_ignores_active_movement_after_bump);
    return UNITY_END();
}

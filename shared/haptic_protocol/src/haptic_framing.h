/**
 * @file haptic_framing.h
 * @brief Lightweight binary UART framing with CRC-8 integrity checking.
 *
 * Frame layout:
 * `[SOF0: 0xAA][SOF1: 0x55][LEN: 1B][PAYLOAD: LEN bytes][CRC8: 1B]`
 * where CRC-8 (polynomial 0x07) is computed over `[LEN, PAYLOAD...]`.
 */

#ifndef HAPTIC_FRAMING_H
#define HAPTIC_FRAMING_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace haptic {

/** @brief First start-of-frame marker byte. */
constexpr uint8_t kFrameSof0 = 0xAA;

/** @brief Second start-of-frame marker byte. */
constexpr uint8_t kFrameSof1 = 0x55;

/** @brief Maximum supported payload size in bytes. */
constexpr size_t kMaxFramePayload = 64;

/** @brief Fixed overhead bytes per frame (SOF0, SOF1, LEN, CRC8). */
constexpr size_t kFrameOverhead = 4;

/**
 * @brief Computes CRC-8 (SMBus polynomial 0x07, init 0x00).
 * @param data Pointer to input bytes.
 * @param len Number of bytes.
 * @return 8-bit CRC value.
 */
inline uint8_t computeCrc8(const uint8_t* data, size_t len) {
    uint8_t crc = 0x00;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit) {
            if (crc & 0x80) {
                crc = static_cast<uint8_t>((crc << 1) ^ 0x07);
            } else {
                crc = static_cast<uint8_t>(crc << 1);
            }
        }
    }
    return crc;
}

/**
 * @brief Encodes a payload into a framed binary buffer.
 * @param payload Pointer to raw payload bytes.
 * @param payload_len Number of payload bytes (1..kMaxFramePayload).
 * @param out_buf Destination buffer (must hold at least payload_len + kFrameOverhead bytes).
 * @param out_cap Capacity of out_buf in bytes.
 * @return Total encoded frame length in bytes, or 0 on invalid arguments.
 */
inline size_t encodeFrame(const uint8_t* payload, size_t payload_len,
                          uint8_t* out_buf, size_t out_cap) {
    if (!payload || !out_buf || payload_len == 0 || payload_len > kMaxFramePayload) {
        return 0;
    }
    const size_t total_len = payload_len + kFrameOverhead;
    if (out_cap < total_len) {
        return 0;
    }

    out_buf[0] = kFrameSof0;
    out_buf[1] = kFrameSof1;
    out_buf[2] = static_cast<uint8_t>(payload_len);
    memcpy(&out_buf[3], payload, payload_len);
    out_buf[3 + payload_len] = computeCrc8(&out_buf[2], 1 + payload_len);
    return total_len;
}

/**
 * @brief Non-blocking byte-by-byte UART frame parser.
 */
class FrameDecoder {
public:
    FrameDecoder() { reset(); }

    /** @brief Resets the parser state machine to wait for the next frame header. */
    void reset() {
        state_ = State::kWaitSof0;
        expected_len_ = 0;
        payload_idx_ = 0;
    }

    /**
     * @brief Feeds one incoming byte into the decoder.
     * @param byte Next byte read from UART.
     * @return true if a complete, CRC-verified frame is now ready in payload() / payloadLength().
     */
    bool feed(uint8_t byte) {
        switch (state_) {
            case State::kWaitSof0:
                if (byte == kFrameSof0) {
                    state_ = State::kWaitSof1;
                }
                return false;

            case State::kWaitSof1:
                if (byte == kFrameSof1) {
                    state_ = State::kWaitLen;
                } else if (byte != kFrameSof0) {
                    state_ = State::kWaitSof0;
                }
                return false;

            case State::kWaitLen:
                if (byte == 0 || byte > kMaxFramePayload) {
                    reset();
                    return false;
                }
                expected_len_ = byte;
                crc_buf_[0] = byte;
                payload_idx_ = 0;
                state_ = State::kReadPayload;
                return false;

            case State::kReadPayload:
                crc_buf_[1 + payload_idx_] = byte;
                ++payload_idx_;
                if (payload_idx_ >= expected_len_) {
                    state_ = State::kWaitCrc;
                }
                return false;

            case State::kWaitCrc: {
                const uint8_t expected_crc = computeCrc8(crc_buf_, 1 + expected_len_);
                const bool valid = (byte == expected_crc);
                last_len_ = valid ? expected_len_ : 0;
                if (valid) {
                    memcpy(last_payload_, &crc_buf_[1], expected_len_);
                }
                reset();
                return valid;
            }
        }
        reset();
        return false;
    }

    /** @brief Pointer to the most recently decoded valid payload. */
    const uint8_t* payload() const { return last_payload_; }

    /** @brief Length in bytes of the most recently decoded valid payload. */
    size_t payloadLength() const { return last_len_; }

private:
    enum class State : uint8_t {
        kWaitSof0,
        kWaitSof1,
        kWaitLen,
        kReadPayload,
        kWaitCrc
    };

    State state_ = State::kWaitSof0;
    uint8_t expected_len_ = 0;
    uint8_t payload_idx_ = 0;
    uint8_t crc_buf_[1 + kMaxFramePayload] = {};
    uint8_t last_payload_[kMaxFramePayload] = {};
    size_t last_len_ = 0;
};

}  // namespace haptic

#endif  // HAPTIC_FRAMING_H

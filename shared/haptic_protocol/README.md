# `haptic_protocol` — Shared Binary Protocol Library

Header-only PlatformIO library shared across all three Haptic microcontrollers via `lib_extra_dirs = ../../shared`. Sharing this library guarantees that `ESP32-CAM`, `ESP32-S3`, and `LILYGO T-Watch-2020 V3` stay 100% wire-compatible.

## Files

| File | Purpose |
| :--- | :--- |
| `library.json` | PlatformIO library manifest (`haptic_protocol` v1.0.0) |
| `src/haptic_protocol.h` | Packed wire structs (`CamDetectionPacket`, `WatchAlertPacket`) and enums (`ProximityZone`, `DirectionZone`, `FallState`, `ObjectClass`, `AlertType`) + string helpers |
| `src/haptic_framing.h` | Binary UART frame encoder (`encodeFrame`), CRC-8 (`computeCrc8`, SMBus poly `0x07`), and non-blocking byte-by-byte `FrameDecoder` |

## UART Binary Frame Format (`ESP32-CAM → ESP32-S3`)

```text
[ SOF0: 0xAA ] [ SOF1: 0x55 ] [ LEN: 1B ] [ PAYLOAD: LEN bytes ] [ CRC8: 1B ]
```

- `CRC8` is computed over `[LEN, PAYLOAD...]`.
- Corrupted frames are silently dropped by `FrameDecoder::feed()`.

## ESP-NOW Payload (`ESP32-S3 → T-Watch`)

`WatchAlertPacket` is transmitted directly as a packed binary struct (well under ESP-NOW's 250-byte limit) carrying alert type, priority, direction, worst proximity zone, all 3 filtered ToF distances (`mm`), detected object class & confidence, fall state, and sequence counter.

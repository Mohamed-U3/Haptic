# Haptic Firmware Documentation {#mainpage}

Welcome to the technical documentation for **Haptic**, an assistive wearable system for blind and visually impaired users.

## Hardware Nodes

1. **ESP32-S3 N16R8 Headset Hub** (`firmware/esp32_s3_hub`)
   - Reads 3 × `VL53L0X` I2C Time-of-Flight sensors (Left `0x30`, Center `0x31`, Right `0x32`) using XSHUT address reassignment.
   - Monitors an `MPU6050` IMU (`0x68`) with a 4-state fall/accident detection state machine (`haptic::FallDetectorLogic`).
   - Receives framed `haptic::CamDetectionPacket` messages from the ESP32-CAM over UART.
   - Dispatches prioritized `haptic::WatchAlertPacket` messages to the wrist unit over ESP-NOW.

2. **ESP32-CAM Vision Node** (`firmware/esp32_cam`)
   - Captures OV2640 frames and exposes the `haptic::IObjectDetector` interface for TinyML object recognition.
   - Transmits CRC-8 framed detection packets over UART to the ESP32-S3 hub.

3. **LILYGO T-Watch-2020 V3 Wrist Unit** (`firmware/twatch_2020_v3`)
   - Receives `haptic::WatchAlertPacket` alerts over ESP-NOW (`haptic::EspNowReceiver`).
   - Drives haptic vibration patterns and I2S speaker announcements for nearby obstacles, recognized objects, and fall emergencies.

## Shared Protocol

All three MCUs share `shared/haptic_protocol` (`haptic_protocol.h` and `haptic_framing.h`) to keep wire structures, enums, and CRC-8 UART framing synchronized.

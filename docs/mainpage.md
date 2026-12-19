# Haptic Firmware Documentation {#mainpage}

Welcome to the technical documentation for **Haptic**, a multi-MCU assistive wearable system for blind and visually impaired users.

## Hardware Nodes

1. **ESP32-S3 N16R8 Headset Hub** (`firmware/esp32_s3_hub`)
   - Reads 3 × `VL53L1X` I2C Time-of-Flight sensors (Left `0x30`, Center `0x31`, Right `0x32`) on a 100 kHz I2C bus using XSHUT address reassignment (`GPIO 4/5/6`).
   - Monitors an `MPU6050` / `MPU6500` IMU (`0x68`) via a direct I2C driver (`haptic::FallDetector`) feeding a 4-state fall/accident detection state machine (`haptic::FallDetectorLogic`).
   - Receives CRC-8 framed `haptic::CamDetectionPacket` messages from the ESP32-CAM over UART1 (`RX=GPIO 18`, `TX=GPIO 17`).
   - Dispatches prioritized `haptic::WatchAlertPacket` messages to the wrist unit over ESP-NOW.
   - Streams 10 Hz `TELEM:` JSON telemetry and accepts interactive serial commands (`SCAN`, `REINIT_TOF`, `RESET_FALL`, `TEST_ALERT`) for the desktop hardware tester GUI (`tools/gui_tester/`).

2. **ESP32-CAM Vision Node** (`firmware/esp32_cam`)
   - Captures OV2640 RGB565 240×240 frames and exposes `haptic::IObjectDetector` with three selectable modes (`HAPTIC_CAM_DETECTOR_MODE`):
     - `0` *(default)*: `haptic::EspDlPersonMotionDetector` — 100% offline built-in `ESP-DL` `HumanFaceDetectMSR01` CNN for person detection + 32×24 frame-difference motion obstacle fallback.
     - `1`: `haptic::EdgeImpulseFomoDetector` — custom multi-class Edge Impulse FOMO TinyML adapter.
     - `2`: `haptic::StubObjectDetector` — mock-cycling UART pipeline tester.
   - Optional Wi-Fi Live Vision Inspector (`haptic::CamDebugWeb`, `HAPTIC_CAM_WEB_DEBUG=1`) serving annotated bounding-box MJPEG video (port `81`), live JSON telemetry, and Flash LED controls (port `80`).
   - Transmits CRC-8 framed detection packets over UART2 (`TX=GPIO 14`, `RX=GPIO 15`) to the ESP32-S3 hub.

3. **LILYGO T-Watch-2020 V3 Wrist Unit** (`firmware/twatch_2020_v3`)
   - Receives `haptic::WatchAlertPacket` alerts over ESP-NOW (`haptic::EspNowReceiver`).
   - Drives non-blocking directional/urgency tactile pulses (`haptic::HapticFeedback`) on `GPIO 4`.
   - Synthesizes 100% offline English voice alerts (`ESP8266SAM`, tuned speed/pitch) for directional obstacles (`"object left/front/right"`, `"stop, left/front/right"`), camera objects (`"person left/front/right"`), low-battery alarms (`<= 20%`), and fall sirens over the `MAX98357A` I2S speaker (`haptic::AudioFeedback`).
   - Latches fall emergency alarms continuously until acknowledged via the physical side button (`AXP202 PEK` on `GPIO 35`).
   - Renders a 240×240 high-contrast status dashboard (`haptic::WatchUi`) with link status, graphical battery bar, live ToF distances, and emergency banners.

## Shared Protocol & Tools

- **Shared Protocol** (`shared/haptic_protocol`): `haptic_protocol.h` and `haptic_framing.h` keep wire structs, enums, and CRC-8 UART framing synchronized across all 3 MCUs.
- **Desktop Hardware Tester** (`tools/gui_tester` & `tools/release/HapticTester.exe`): Real-time Tkinter dashboard for verifying ToF distances, IMU/fall state, ESP32-CAM UART packets, and ESP-NOW TX status.

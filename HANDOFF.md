# Haptic — Project Handoff Document

> **Purpose**: Complete technical context for resuming development of the **Haptic** assistive wearable project with any AI assistant or developer.

---

## 1. Project Overview

**Haptic** is a multi-MCU assistive wearable device for blind and visually impaired users consisting of a **3D-printed smart headset** and a **wrist-worn feedback unit**:

| Node | MCU / Board | Physical Location | Role | PlatformIO Folder |
| :--- | :--- | :--- | :--- | :--- |
| **Headset Hub** | `ESP32-S3 N16R8` (16 MB QIO Flash, 8 MB OPI PSRAM) | 3D-printed headset | 3× `VL53L1X` ToF obstacle avoidance, `MPU6050/MPU6500` fall detection, UART receiver from CAM, ESP-NOW alert hub | `firmware/esp32_s3_hub` |
| **Vision Node** | `AI-Thinker ESP32-CAM` (OV2640 + PSRAM) | 3D-printed headset | Camera capture + Edge Impulse FOMO TinyML object detection → CRC-8 framed UART packets to ESP32-S3 | `firmware/esp32_cam` |
| **Wrist Unit** | `LILYGO T-Watch-2020 V3` | User wrist | Receives ESP-NOW `WatchAlertPacket` → directional/urgency vibration patterns + I2S speaker voice/alarm audio | `firmware/twatch_2020_v3` |

All three PlatformIO projects share the header-only binary protocol library at `shared/haptic_protocol` via `lib_extra_dirs = ../../shared`.

---

## 2. Verified Hardware & Wiring

### ESP32-S3 N16R8 (`firmware/esp32_s3_hub/include/pins.h` & `config.h`)
- **Serial Port Note**: `platformio.ini` uses `-DARDUINO_USB_CDC_ON_BOOT=0` so `Serial` prints on the board's **UART** USB-C port (`115200` baud).
- **I2C Bus**: `100 kHz` Standard Mode (`SDA = GPIO 8`, `SCL = GPIO 9`).
- **Time-of-Flight Sensors (Verified Silicon: `VL53L1X`, reg16 `0x010F = 0xEA`)**:
  - Left: `XSHUT = GPIO 4` → reassigned to I2C `0x30`
  - Center: `XSHUT = GPIO 5` → reassigned to I2C `0x31`
  - Right: `XSHUT = GPIO 6` → reassigned to I2C `0x32` *(currently unconnected in bench setup; 2/3 online verified)*
- **IMU (Verified Silicon: `MPU6500`, `WHO_AM_I = 0x70` at `0x68`)**:
  - Uses direct `Wire` I2C driver in `fall_detector.cpp` supporting `MPU6050 (0x68)`, `MPU6500 (0x70)`, `MPU9250 (0x71)`, `MPU9255 (0x73)`, and clones (`0x98`).
  - Fall state machine (`fall_logic.h`): `kNormal` → `kFreeFall (<0.45g)` / `kImpactDetected (>2.8g)` → `kFallConfirmed` (after `1.5s` stillness `|gyro| <= 0.50 rad/s`).
- **UART Link (ESP32-CAM ↔ ESP32-S3, 115200 bps 8N1)**:
  - `ESP32-CAM GPIO 14 (TX)` → `ESP32-S3 GPIO 18 (RX)`
  - `ESP32-CAM GPIO 15 (RX)` → `ESP32-S3 GPIO 17 (TX)`
  - `GND` → `GND`
- **ESP-NOW Link (ESP32-S3 → T-Watch)**:
  - Defaults to broadcast `FF:FF:FF:FF:FF:FF` (`config::kTWatchPeerMac`) for zero-config pairing. Replace with the T-Watch's printed STA MAC for unicast.

---

## 3. Git Branch Map

| Branch | Purpose | Status |
| :--- | :--- | :--- |
| `master` | Main integration branch (all verified firmware, GUI tester, docs, CI) | Active & up to date |
| `GUI_tester` | Feature branch used to develop the Tkinter hardware tester GUI & `.exe` release | Merged into `master` |
| `cam_stream_test` | Standalone ESP32-CAM Wi-Fi AP (`Haptic-CAM` / `12345678`) live MJPEG stream (`:81/stream`) + Flash LED (`:80/flash`) test tool | Kept separate for camera lens/focus testing |

---

## 4. Current Project Status

### Completed & Hardware-Verified
- [x] Full Git monorepo with 3 standalone PlatformIO projects + `shared/haptic_protocol` (packed structs + CRC-8 UART framing).
- [x] **ESP32-S3 Hub**: 3× `VL53L1X` XSHUT driver, `MPU6500/MPU6050` direct I2C fall detector, non-blocking CAM UART link, ESP-NOW transmitter, descriptive `scanI2cBus()`, 10 Hz `TELEM:` JSON stream, and serial commands (`SCAN`, `REINIT_TOF`, `RESET_FALL`, `TEST_ALERT`). Verified live on real hardware (2× VL53L1X + MPU6500 + ESP-NOW 122/122 OK).
- [x] **ESP32-CAM**: OV2640 hardware verified via live MJPEG stream (`cam_stream_test`). Built-in 100% offline **ESP-DL `HumanFaceDetectMSR01` CNN + 32×24 motion obstacle detector** (`espdl_detector.h/.cpp`, default `HAPTIC_CAM_DETECTOR_MODE=0`), **Wi-Fi Live Vision Inspector** (`cam_debug_web.h/.cpp`, SoftAP `Haptic-CAM`/`12345678` → `http://192.168.4.1/` with real-time green/orange bounding boxes, `/status` JSON, and Flash LED), plus Edge Impulse FOMO adapter (`mode=1`) and Mock UART test mode (`mode=2`).
- [x] **Desktop Hardware Tester GUI**: `tools/gui_tester/haptic_tester.py`, `tools/run_gui_tester.cmd`, and standalone Windows release `tools/release/HapticTester.exe`.
- [x] **DevOps, Docs & Releases**: `Doxyfile`, `docs/mainpage.md`, `.clang-format`, `.github/workflows/ci.yml` (3-board compile + native Unity tests), `.github/workflows/docs.yml` (Doxygen + Graphviz → GitHub Pages on `master`), and `.github/workflows/release.yml` (automated GitHub Releases on any `v*` tag attaching all 3 `.bin` firmwares, `HapticTester-win64.exe`, and `haptic-docs.zip`). First official release tagged **`v1.0`**.
- **Important Platform Pin**: All three `platformio.ini` files pin **`platform = espressif32@6.12.0`** (Arduino-ESP32 2.x). Do **not** unpin to 9.x / Arduino-ESP32 4.x, as `TTGO TWatch Library@1.4.2` and built-in `human_face_detect_msr01.hpp` require 6.12.0.
- [x] **Phase 3 — LILYGO T-Watch-2020 V3** *(Hardware-Verified Live End-to-End)*:
  - Non-blocking directional & urgency vibration pattern engine (`haptic_feedback.h/.cpp` on `MOTOR_PIN = GPIO 4`: Left 1 pulse, Center 2 pulses, Right 3 pulses, Critical rapid burst, Fall SOS).
  - Offline I2S speaker (`MAX98357A` powered via `AXP202 LDO3`, `BCK=26, WS=25, DOUT=33`) with tuned `ESP8266SAM` (`SetSpeed(90)`, `SetPitch(60)`) speaking directional obstacles (`"object left/front/right"`, `"stop, left/front/right"`), camera detections (`"person left/front/right"`), low-battery chime + `"low battery"` (`<=20%`), and fall siren + `"emergency, fall detected"` (`audio_feedback.h/.cpp`).
  - **Latched Fall Emergency Alarm**: repeats SOS vibration + siren + voice continuously until the user presses the physical side button (`AXP202 PEK` on `GPIO 35`), which immediately silences the alarm and speaks `"alarm off"`.
  - Minimalist 240×240 high-contrast TFT status dashboard (`watch_ui.h/.cpp`: link dot, color-coded graphical battery bar + %, Left/Center/Right ToF mm cards, detected object banner, red `FALL DETECTED! / PRESS BTN TO STOP` banner, and red `LOW BATTERY` footer).

### Optional Future Enhancements
- [ ] Train & drop a custom multi-class Edge Impulse FOMO model into `firmware/esp32_cam/lib/` and set `HAPTIC_CAM_DETECTOR_MODE 1` in `firmware/esp32_cam/include/config.h`.
- [ ] Connect the 3rd `VL53L1X` (Right, `GPIO 6` → `0x32`) and mount all headset electronics inside the 3D-printed enclosure.
- [ ] Set `HAPTIC_CAM_WEB_DEBUG 0` in `firmware/esp32_cam/include/config.h` for headless battery-saving deployment, and lock `kTWatchPeerMac` in `firmware/esp32_s3_hub/include/config.h` to the T-Watch's STA MAC for unicast ESP-NOW.

---

## 5. Essential Commands

```powershell
# PlatformIO binary on this Windows machine:
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"

# Build all 3 boards
& $pio run -d firmware/esp32_s3_hub -e esp32_s3_n16r8
& $pio run -d firmware/esp32_cam
& $pio run -d firmware/twatch_2020_v3

# Generate Doxygen HTML docs locally
doxygen Doxyfile

# Launch Desktop Hardware Tester GUI
tools\run_gui_tester.cmd
# Or double-click standalone EXE (no Python required):
tools\release\HapticTester.exe
# Publish a new automated GitHub Release (builds all 3 bins + docs + GUI exe)
git tag -a v1.1 -m "Haptic v1.1"
git push github v1.1
```

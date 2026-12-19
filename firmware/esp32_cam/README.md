# `esp32_cam` — AI-Thinker ESP32-CAM Vision Node Firmware

Mounted in the 3D-printed headset alongside the ESP32-S3. Captures `240×240` RGB565 frames from the OV2640 camera, runs **100% offline object/person detection**, transmits CRC-8 framed `CamDetectionPacket` messages over UART to the ESP32-S3, and optionally serves a **Wi-Fi Live Vision Inspector** with real-time bounding boxes.

## Detector Modes (`include/config.h` → `HAPTIC_CAM_DETECTOR_MODE`)

| Mode | Implementation | Description |
| :---: | :--- | :--- |
| **`0`** *(default)* | `EspDlPersonMotionDetector` (`espdl_detector.h/.cpp`) | Built-in 100% offline **ESP-DL `HumanFaceDetectMSR01` quantized CNN** for person detection + fast **32×24 luma motion** fallback for moving obstacles |
| **`1`** | `EdgeImpulseFomoDetector` (`edge_impulse_detector.h/.cpp`) | Custom multi-class Edge Impulse FOMO TinyML model (see [EDGE_IMPULSE_SETUP.md](EDGE_IMPULSE_SETUP.md)) |
| **`2`** | `StubObjectDetector` (`detector.h`) | Cycles simulated detections every 2.5 s for testing the UART → S3 → T-Watch pipeline |

## Live Wi-Fi Vision Inspector (`HAPTIC_CAM_WEB_DEBUG=1`)

When enabled (default for bench testing), the ESP32-CAM broadcasts a SoftAP so you can see exactly what it detects in real time while still forwarding packets to the ESP32-S3:
1. Connect Wi-Fi to **`Haptic-CAM`** (Password: **`12345678`**).
2. Open **`http://192.168.4.1/`** in any browser.
   - **Port `81` (`/stream`)**: Live annotated MJPEG video with Left/Center/Right guides, **green** person boxes, and **orange** motion boxes.
   - **Port `80` (`/`, `/status`, `/flash`)**: Live JSON telemetry panel and instant **Flash LED ON/OFF** controls (`GPIO 4`).

Set `#define HAPTIC_CAM_WEB_DEBUG 0` in `include/config.h` for headless battery-saving deployment.

## UART Wiring to ESP32-S3 (`115200` bps, 8N1)

| ESP32-CAM Pin | Connects To |
| :---: | :--- |
| **`GPIO 14` (UART2 TX)** | ESP32-S3 `GPIO 18` (RX) |
| **`GPIO 15` (UART2 RX)** | ESP32-S3 `GPIO 17` (TX) |
| **`GND`** | ESP32-S3 `GND` |

## Build & Flash

```bash
# Compile firmware (pinned to espressif32@6.12.0)
pio run -d firmware/esp32_cam

# Upload to AI-Thinker ESP32-CAM
pio run -d firmware/esp32_cam -t upload
```

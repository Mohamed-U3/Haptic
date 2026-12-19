# `esp32_s3_hub` — ESP32-S3 N16R8 Headset Hub Firmware

Main sensor fusion and alert hub mounted in the 3D-printed headset. Reads **3× `VL53L1X` ToF sensors**, monitors an **`MPU6050`/`MPU6500` IMU** for falls/accidents, receives object detections from the **ESP32-CAM** over UART, and transmits prioritized alerts to the **LILYGO T-Watch-2020 V3** over **ESP-NOW**.

## Key Features

- **3× `VL53L1X` ToF Array (`tof_array.h/.cpp`)**: Sequential `XSHUT` boot-time address reassignment (`0x30` Left, `0x31` Center, `0x32` Right), non-blocking `dataReady()` polling, and 3-sample median filtering.
- **Direct I2C Fall Detector (`fall_detector.h/.cpp`, `fall_logic.h`)**: Supports `MPU6050` (`0x68`), `MPU6500` (`0x70`), `MPU9250` (`0x71`), and clones (`0x98`) with a 4-state fall state machine (`kNormal → kFreeFall / kImpactDetected → kFallConfirmed`).
- **ESP32-CAM UART Link (`cam_uart_link.h/.cpp`)**: Non-blocking CRC-8 binary frame decoder on `UART1`.
- **ESP-NOW Transmitter (`espnow_link.h/.cpp`)**: Ultra-low-latency wireless link to the T-Watch (defaults to broadcast `FF:FF:FF:FF:FF:FF` for zero-config pairing; configurable in `include/config.h`).
- **Diagnostics & GUI Tester Support**: Descriptive `scanI2cBus()` on boot, 10 Hz `TELEM:` JSON telemetry stream, and interactive serial commands (`SCAN`, `REINIT_TOF`, `RESET_FALL`, `TEST_ALERT`).

## GPIO Wiring (`include/pins.h`)

| Signal | ESP32-S3 GPIO | Target | Notes |
| :--- | :---: | :--- | :--- |
| **I2C SDA** | `GPIO 8` | 3× VL53L1X + IMU `SDA` | 100 kHz Standard Mode |
| **I2C SCL** | `GPIO 9` | 3× VL53L1X + IMU `SCL` | 100 kHz Standard Mode |
| **ToF Left XSHUT** | `GPIO 4` | VL53L1X #0 `XSHUT` | Assigned `0x30` |
| **ToF Center XSHUT** | `GPIO 5` | VL53L1X #1 `XSHUT` | Assigned `0x31` |
| **ToF Right XSHUT** | `GPIO 6` | VL53L1X #2 `XSHUT` | Assigned `0x32` |
| **MPU INT** | `GPIO 7` | IMU `INT` | Optional |
| **CAM UART RX** | `GPIO 18` | ESP32-CAM `TX` (`GPIO 14`) | 115200 bps, 8N1 |
| **CAM UART TX** | `GPIO 17` | ESP32-CAM `RX` (`GPIO 15`) | 115200 bps, 8N1 |

## Build, Flash & Test

```bash
# Compile firmware (pinned to espressif32@6.12.0)
pio run -d firmware/esp32_s3_hub -e esp32_s3_n16r8

# Flash to ESP32-S3 N16R8
pio run -d firmware/esp32_s3_hub -e esp32_s3_n16r8 -t upload

# Open Serial Monitor (plug into UART USB-C port, 115200 baud)
pio device monitor -d firmware/esp32_s3_hub -b 115200

# Run host-side Unity unit tests (framing, proximity, fall state machine)
pio test -d firmware/esp32_s3_hub -e native
```

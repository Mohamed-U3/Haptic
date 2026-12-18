# Haptic ESP32-S3 Hardware GUI Tester

Desktop GUI dashboard for testing every sensor and link connected to the **ESP32-S3 N16R8** headset hub in real time over USB Serial (`115200` baud).

## Features
- **3× VL53L1X ToF Sensors** (`0x30` Left, `0x31` Center, `0x32` Right): live online status, millimeter distance readout, and color-coded proximity bars.
- **MPU6050 / MPU6500 IMU & Fall Detector** (`0x68`): live 3-axis acceleration (g), 3-axis gyroscope (rad/s), scrolling `|a|` sparkline with free-fall (`0.45g`) and impact (`2.8g`) threshold markers, and fall state banner.
- **ESP32-CAM UART & ESP-NOW**: latest received object detection and live ESP-NOW TX counters.
- **Interactive Controls**: `Scan I2C Bus`, `Re-Init ToF`, `Reset Fall State`, and `Send Test Alert` to T-Watch.
- **Readable Serial Console**: displays boot explanations and I2C scan details without clutter from raw telemetry frames.

## Quick Start

1. Flash `firmware/esp32_s3_hub` from the **`GUI_tester`** branch to your ESP32-S3.
2. Install dependency (once):
   ```bash
   pip install -r tools/gui_tester/requirements.txt
   ```
3. Launch the GUI:
   ```bash
   python tools/gui_tester/haptic_tester.py
   ```
4. Select your ESP32-S3 COM port and click **Connect**.

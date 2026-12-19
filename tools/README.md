# `tools/` — Desktop Testing Utilities & Releases

Companion desktop tools for bench-testing and diagnosing the **Haptic** hardware without needing to parse raw serial logs manually.

## Contents

| Path | Description |
| :--- | :--- |
| [`gui_tester/`](gui_tester/) | Python Tkinter real-time dashboard (`haptic_tester.py`) visualizing all 3 `VL53L1X` ToF sensors, live `MPU6050/MPU6500` `|a|` sparkline & fall state, `ESP32-CAM` UART detections, `ESP-NOW` TX counters, and interactive `SCAN` / `REINIT_TOF` / `RESET_FALL` / `TEST_ALERT` buttons |
| [`run_gui_tester.cmd`](run_gui_tester.cmd) | One-click Windows launcher that checks Python/`pyserial` and runs `gui_tester/haptic_tester.py` |
| [`release/HapticTester.exe`](release/HapticTester.exe) | Standalone Windows 64-bit executable packaged with PyInstaller — double-click to run with **no Python installation required** |

## Quick Launch (Windows)

- **No Python needed**: Double-click `tools\release\HapticTester.exe`
- **From source**: Double-click `tools\run_gui_tester.cmd` or run `python tools/gui_tester/haptic_tester.py`

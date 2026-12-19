# `twatch_2020_v3` — LILYGO T-Watch-2020 V3 Wrist Unit Firmware

Worn on the user's wrist. Receives prioritized `WatchAlertPacket` alerts from the ESP32-S3 headset hub over **ESP-NOW** and delivers multi-modal tactile + spoken audio feedback.

## Key Features

- **Directional & Urgency Haptic Patterns (`haptic_feedback.h/.cpp`, `GPIO 4`)**:
  - **Left**: 1 crisp pulse | **Center**: 2 pulses | **Right**: 3 quick pulses
  - **Critical (≤ 400 mm)**: Strong double burst | **Fall Emergency**: Continuous SOS pattern
- **100% Offline Voice & Alarms (`audio_feedback.h/.cpp`, `MAX98357A` I2S via `AXP202 LDO3`)**:
  - Tuned `ESP8266SAM` voice (`SetSpeed(90)`, `SetPitch(60)`) with zero SD card or WAV files required:
    - Medium / Near ToF obstacle: **`"object left"`**, **`"object front"`**, **`"object right"`**
    - Critical ToF obstacle (≤ 400 mm): warning beep + **`"stop, left"`**, **`"stop, front"`**, **`"stop, right"`**
    - ESP32-CAM detections: **`"person left / front / right"`** (or any `ObjectClass`)
    - Low Battery (≤ 20%, not charging): descending chime + **`"low battery"`** every 60 s
- **Latched Fall Emergency Alarm + Side Button Stop (`main.cpp`)**:
  - When a fall is confirmed, the watch latches into emergency mode—repeating the SOS vibration, 2-tone siren, and `"emergency, fall detected"` indefinitely.
  - Pressing the physical **side button** (`AXP202 PEK` on `GPIO 35`) immediately stops the alarm, clears the red banner, and speaks **`"alarm off"`**.
- **240×240 High-Contrast Status UI (`watch_ui.h/.cpp`)**:
  - Live ESP-NOW link dot, color-coded **graphical battery bar + %**, Left/Center/Right ToF millimeter cards, detected object banner, red `FALL DETECTED! / PRESS BTN TO STOP` banner, and red `LOW BATTERY` footer.

## Build & Flash

```bash
# Compile firmware (pinned to espressif32@6.12.0 & TTGO TWatch Library@^1.4.2)
pio run -d firmware/twatch_2020_v3

# Flash to LILYGO T-Watch-2020 V3
pio run -d firmware/twatch_2020_v3 -t upload

# Open Serial Monitor (prints Wi-Fi STA MAC address for optional unicast pairing)
pio device monitor -d firmware/twatch_2020_v3 -b 115200
```

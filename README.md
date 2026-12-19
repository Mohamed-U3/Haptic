<div align="center">

<!-- Animated Wave Header -->
<img src="https://capsule-render.vercel.app/api?type=waving&color=0:0F2027,50:203A43,100:2C5364&height=210&section=header&text=HAPTIC&fontSize=72&fontColor=ffffff&animation=fadeIn&fontAlignY=38&desc=Assistive%20Wearable%20Navigation%20and%20Safety%20System&descAlignY=62&descSize=18" width="100%" alt="Haptic Banner"/>

<!-- Animated Typing Subtitle -->
<a href="https://github.com">
  <img src="https://readme-typing-svg.demolab.com?font=Fira+Code&weight=600&size=20&duration=2800&pause=900&color=00D4FF&center=true&vCenter=true&width=720&lines=3x+VL53L1X+ToF+Obstacle+Avoidance+%F0%9F%93%A1;MPU6050%2FMPU6500+Fall+and+Accident+Detection+%F0%9F%9A%A8;ESP32-CAM+Vision+%2B+ESP-NOW+Wrist+Haptics+%E2%8C%9A;Empowering+Independence+for+the+Visually+Impaired+%E2%9C%A8" alt="Typing SVG" />
</a>

<br/>

<!-- Tech Stack & Status Badges -->
![ESP32-S3](https://img.shields.io/badge/ESP32--S3-N16R8-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![ESP32-CAM](https://img.shields.io/badge/ESP32--CAM-OV2640-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![T-Watch](https://img.shields.io/badge/LILYGO-T--Watch%202020%20V3-1E90FF?style=for-the-badge&logo=smartthings&logoColor=white)
![PlatformIO](https://img.shields.io/badge/PlatformIO-Build-FF7F00?style=for-the-badge&logo=platformio&logoColor=white)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Doxygen](https://img.shields.io/badge/Docs-Doxygen-2C4AA8?style=for-the-badge&logo=doxygen&logoColor=white)

<p align="center">
  <a href="#-system-architecture">Architecture</a> •
  <a href="#-hardware-nodes">Hardware</a> •
  <a href="#-esp32-s3-wiring-map">Wiring</a> •
  <a href="#-fall-detection-state-machine">Fall Detection</a> •
  <a href="#-getting-started">Getting Started</a> •
  <a href="#-documentation--ci">Docs & CI</a>
</p>

</div>

---

## 🌟 Overview

**Haptic** is an open-source, multi-MCU assistive wearable device engineered for **blind and visually impaired users**. It pairs a **3D-printed smart headset** with a **wrist-worn haptic & voice feedback watch** to deliver real-time spatial awareness, object identification, and emergency fall detection—with zero reliance on Wi-Fi routers or external infrastructure.

<table>
  <tr>
    <td align="center" width="33%">
      <h3>📡 3-Zone Obstacle Sensing</h3>
      <p>Three <code>VL53L1X</code> I2C Time-of-Flight sensors (Left, Center, Right) measure distances up to 4 m with median filtering and directional hazard classification.</p>
    </td>
    <td align="center" width="33%">
      <h3>🚨 Fall & Accident Guard</h3>
      <p>An onboard <code>MPU6050</code> IMU runs a 4-state fall-detection state machine (Free-Fall → Impact → Immobility) to trigger immediate emergency alerts.</p>
    </td>
    <td align="center" width="33%">
      <h3>⌚ Tactile & Voice Wrist Alerts</h3>
      <p>A <code>LILYGO T-Watch-2020 V3</code> receives ultra-low-latency <strong>ESP-NOW</strong> alerts to vibrate directionally and announce objects detected by the <code>ESP32-CAM</code>.</p>
    </td>
  </tr>
</table>

---

## 🧠 System Architecture

```mermaid
flowchart LR
    subgraph Headset["🎧 3D-Printed Smart Headset"]
        direction TB
        CAM["📷 ESP32-CAM\n(OV2640 + TinyML Interface)"]
        TOF_L["📡 VL53L1X Left\nI2C 0x30"]
        TOF_C["📡 VL53L1X Center\nI2C 0x31"]
        TOF_R["📡 VL53L1X Right\nI2C 0x32"]
        MPU["🧭 MPU6050/MPU6500\nI2C 0x68"]
        S3["⚡ ESP32-S3 N16R8\nMain Sensor & Alert Hub"]

        TOF_L & TOF_C & TOF_R & MPU -->|100 kHz I2C + XSHUT| S3
        CAM -->|UART 115200 bps\nCRC-8 Framed Binary| S3
    end

    subgraph Wrist["⌚ User Wrist"]
        TW["LILYGO T-Watch-2020 V3\nVibration Motor + I2S Speaker"]
    end

    S3 ==>|ESP-NOW Wireless\nPrioritized WatchAlertPacket| TW

    style Headset fill:#0f2027,stroke:#00d4ff,stroke-width:2px,color:#ffffff
    style Wrist fill:#1a1a2e,stroke:#ff7f00,stroke-width:2px,color:#ffffff
    style S3 fill:#203a43,stroke:#00d4ff,stroke-width:2px,color:#ffffff
    style TW fill:#2c2c54,stroke:#ff7f00,stroke-width:2px,color:#ffffff
```

---

## 🧩 Hardware Nodes

Each microcontroller lives in its own self-contained **PlatformIO** project and shares a single header-only binary protocol library ([`shared/haptic_protocol`](shared/haptic_protocol)).

| Node | MCU / Board | Location | Key Responsibilities | Firmware |
| :--- | :--- | :--- | :--- | :--- |
| **Headset Hub** | `ESP32-S3 N16R8` (16 MB Flash / 8 MB OPI PSRAM) | 3D-Printed Headset | 3× `VL53L1X` ToF ranging, `MPU6050/MPU6500` fall detection, UART framing receiver, prioritized ESP-NOW transmitter | [`firmware/esp32_s3_hub`](firmware/esp32_s3_hub) |
| **Vision Node** | `AI-Thinker ESP32-CAM` (OV2640) | 3D-Printed Headset | Built-in offline ESP-DL person CNN + motion detector, Edge Impulse FOMO adapter, Wi-Fi live bounding-box Vision Inspector, CRC-8 UART TX | [`firmware/esp32_cam`](firmware/esp32_cam) |
| **Wrist Unit** | `LILYGO T-Watch-2020 V3` | User Wrist | ESP-NOW alert receiver, directional vibration patterns, offline I2S voice alerts & low-battery alarm, latched fall alarm with side-button stop, 240×240 status UI | [`firmware/twatch_2020_v3`](firmware/twatch_2020_v3) |

---

## 🔌 ESP32-S3 Wiring Map

All three `VL53L1X` sensors and the `MPU6050/MPU6500` share a single 100 kHz I2C bus. On boot, `TofArray` holds all `XSHUT` pins `LOW` and brings each sensor online one by one to assign unique I2C addresses (`0x30`, `0x31`, `0x32`).

| Signal | ESP32-S3 GPIO | Target Device / Pin | Details |
| :--- | :---: | :--- | :--- |
| **I2C SDA** | `GPIO 8` | 3× VL53L1X + IMU `SDA` | Shared 100 kHz bus |
| **I2C SCL** | `GPIO 9` | 3× VL53L1X + IMU `SCL` | Shared 100 kHz bus |
| **ToF Left XSHUT** | `GPIO 4` | VL53L1X #0 `XSHUT` | Reassigned to `0x30` |
| **ToF Center XSHUT** | `GPIO 5` | VL53L1X #1 `XSHUT` | Reassigned to `0x31` |
| **ToF Right XSHUT** | `GPIO 6` | VL53L1X #2 `XSHUT` | Reassigned to `0x32` |
| **MPU6050 INT** | `GPIO 7` | MPU6050 `INT` | Optional interrupt (`0x68`) |
| **CAM UART RX** | `GPIO 18` | ESP32-CAM `TX` (`GPIO 14`) | 115200 bps, 8N1 |
| **CAM UART TX** | `GPIO 17` | ESP32-CAM `RX` (`GPIO 15`) | 115200 bps, 8N1 |

### 📏 Proximity Zones

| Zone | Distance Range | Priority | Wrist Feedback |
| :--- | :---: | :---: | :--- |
| 🟢 **Clear** | `> 2000 mm` | — | No alert |
| 🔵 **Far** | `1401 – 2000 mm` | Low | Logged / standby |
| 🟡 **Medium** | `801 – 1400 mm` | `120` | Directional pulse + `"object left/front/right"` |
| 🟠 **Near** | `401 – 800 mm` | `180` | Directional pulse + `"object left/front/right"` + beeps |
| 🔴 **Critical** | `≤ 400 mm` | `220` | Strong burst + beep + `"stop, left/front/right"` |

---

## 🚨 Fall Detection State Machine

The `MPU6050` feeds `haptic::FallDetectorLogic` at 50 Hz to separate genuine falls from everyday bumps or walking:

```mermaid
stateDiagram-v2
    [*] --> kNormal
    kNormal --> kFreeFall: |a| < 0.45 g
    kNormal --> kImpactDetected: |a| > 2.80 g
    kFreeFall --> kImpactDetected: |a| > 2.80 g
    kFreeFall --> kNormal: Timeout > 600 ms
    kImpactDetected --> kFallConfirmed: |gyro| <= 0.50 rad/s for 1.5 s
    kImpactDetected --> kNormal: Active movement resumes
    kFallConfirmed --> kNormal: Auto-reset after 5.0 s
```

---

## 📂 Repository Structure

```text
Haptic/
├── .github/workflows/
│   ├── ci.yml                 # Automated 3-board PlatformIO builds + Unity unit tests
│   └── docs.yml               # Automated Doxygen + Graphviz -> GitHub Pages deploy
├── docs/
│   └── mainpage.md            # Doxygen documentation landing page
├── shared/
│   └── haptic_protocol/       # Shared binary packets, enums, and CRC-8 UART framing
├── firmware/
│   ├── esp32_s3_hub/          # ESP32-S3 N16R8 hub firmware + native Unity tests
│   ├── esp32_cam/             # ESP32-CAM vision node + Edge Impulse FOMO adapter
│   └── twatch_2020_v3/        # LILYGO T-Watch-2020 V3 wrist feedback firmware
├── tools/
│   ├── gui_tester/            # Python Tkinter live hardware tester GUI
│   ├── release/               # Standalone Windows HapticTester.exe release
│   └── run_gui_tester.cmd     # One-click Windows launcher for the GUI tester
├── HANDOFF.md                 # Complete project state & AI/developer handoff guide
├── Doxyfile                   # Doxygen configuration
└── .clang-format              # Uniform C++17 formatting rules
```

---

## 🚀 Getting Started

<details open>
<summary><strong>🛠️ Prerequisites</strong></summary>

- [PlatformIO Core](https://platformio.org/) (CLI or VS Code extension)
- [Git](https://git-scm.com/)
- [Doxygen](https://www.doxygen.nl/) *(optional, for local HTML documentation builds)*

</details>

<details open>
<summary><strong>⚡ Build & Flash Firmware</strong></summary>

```bash
# 1. Build ESP32-S3 N16R8 Headset Hub
pio run -d firmware/esp32_s3_hub -e esp32_s3_n16r8

# 2. Build ESP32-CAM Vision Node
pio run -d firmware/esp32_cam

# 3. Build LILYGO T-Watch-2020 V3 Wrist Unit
pio run -d firmware/twatch_2020_v3

# Flash any board by adding `-t upload` (e.g. ESP32-S3):
pio run -d firmware/esp32_s3_hub -e esp32_s3_n16r8 -t upload
```

</details>

<details>
<summary><strong>🧪 Run Native Unit Tests</strong></summary>

Runs host-side Unity tests for UART CRC-8 framing, proximity classification, and the fall-detection state machine (no hardware required):

```bash
pio test -d firmware/esp32_s3_hub -e native
```

</details>

---

## 📚 Documentation & CI

- **Local Doxygen Build**:
  ```bash
  doxygen Doxyfile
  ```
  Then open `docs/html/index.html` in your browser.
- **GitHub Pages Auto-Deploy**: Every push to `master` runs [`.github/workflows/docs.yml`](.github/workflows/docs.yml), generates Doxygen HTML with interactive Graphviz SVG diagrams, and deploys directly to **GitHub Pages**.
- **Continuous Integration**: Every push and pull request to `master` runs [`.github/workflows/ci.yml`](.github/workflows/ci.yml) to compile all three PlatformIO projects and execute the Unity test suite.

---

<div align="center">

<!-- Animated Wave Footer -->
<img src="https://capsule-render.vercel.app/api?type=waving&color=0:2C5364,50:203A43,100:0F2027&height=110&section=footer" width="100%" alt="Haptic Footer"/>

</div>

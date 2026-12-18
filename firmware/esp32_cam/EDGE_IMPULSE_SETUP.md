# Edge Impulse FOMO TinyML Setup (ESP32-CAM)

This firmware includes a ready-to-use `EdgeImpulseFomoDetector` adapter (`include/edge_impulse_detector.h` & `src/edge_impulse_detector.cpp`) for 100% offline object detection on the ESP32-CAM.

## 1. Train & Export Your FOMO Model
1. Create a free project on [Edge Impulse Studio](https://studio.edgeimpulse.com/).
2. Collect/upload labeled images using class names matching `haptic::ObjectClass`:
   `person`, `car`, `bicycle`, `stairs`, `door`, `chair`, `table`, `wall`.
3. Create an Impulse:
   - **Image**: `96×96` (Fit shortest axis)
   - **Processing block**: `Image` (RGB)
   - **Learning block**: `Object Detection (Images)` → **FOMO (MobileNetV2 0.35)**
4. Train the model, then go to **Deployment → Arduino library** → enable **Quantized (int8)** → click **Build**.

## 2. Drop Into PlatformIO & Enable
1. Extract the downloaded `.zip` folder into:
   ```text
   firmware/esp32_cam/lib/<your_project>_inferencing/
   ```
2. Open `firmware/esp32_cam/include/config.h` and set:
   ```cpp
   #define HAPTIC_CAM_USE_EDGE_IMPULSE 1
   ```
3. If your exported header is not named `haptic_inferencing.h`, update `HAPTIC_EI_HEADER` in `include/edge_impulse_detector.h` (e.g., `#define HAPTIC_EI_HEADER <my_project_inferencing.h>`).
4. Build and upload:
   ```bash
   pio run -d firmware/esp32_cam -t upload
   ```

## 3. Testing Before You Export a Model (Mock Mode)
By default, `HAPTIC_CAM_MOCK_TEST` is `1`, so the ESP32-CAM captures real QVGA frames and sends a simulated detection (`person`, `chair`, `stairs`, `door`, `car`) over UART every **2.5 seconds**:
- Wire `ESP32-CAM GPIO 14 (TX)` → `ESP32-S3 GPIO 18 (RX)`
- Wire `ESP32-CAM GPIO 15 (RX)` → `ESP32-S3 GPIO 17 (TX)`
- Wire `GND` → `GND`
- Open `tools/release/HapticTester.exe` on your ESP32-S3 and watch the **`ESP32-CAM:`** status bar update live!

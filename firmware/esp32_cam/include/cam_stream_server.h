/**
 * @file cam_stream_server.h
 * @brief Lightweight MJPEG HTTP streaming server for testing OV2640 focus & image quality.
 */

#ifndef HAPTIC_CAM_STREAM_SERVER_H
#define HAPTIC_CAM_STREAM_SERVER_H

namespace haptic {

/**
 * @brief Starts a Wi-Fi Access Point and HTTP MJPEG preview server on port 80.
 */
class CamStreamServer {
public:
    /**
     * @brief Brings up the SoftAP ("Haptic-CAM") and starts the HTTP server.
     * @return true if the server started successfully.
     */
    bool begin();
};

}  // namespace haptic

#endif  // HAPTIC_CAM_STREAM_SERVER_H

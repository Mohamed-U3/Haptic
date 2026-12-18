/**
 * @file cam_stream_server.cpp
 * @brief MJPEG HTTP server implementation using ESP-IDF esp_http_server.
 */

#include "cam_stream_server.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_camera.h>
#include <esp_http_server.h>
#include <stdio.h>
#include <string.h>

#include "config.h"

namespace haptic {

namespace {

constexpr const char* kStreamContentType = "multipart/x-mixed-replace;boundary=hapticframe";
constexpr const char* kStreamBoundary = "\r\n--hapticframe\r\n";
constexpr const char* kStreamPartHdr = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

constexpr const char* kIndexHtml = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>Haptic ESP32-CAM Live Preview</title>
  <style>
    body { margin:0; font-family:system-ui,sans-serif; background:#0f172a; color:#f8fafc;
           display:flex; flex-direction:column; align-items:center; padding:20px; }
    h1 { color:#38bdf8; margin:0 0 6px; font-size:1.4rem; }
    p  { color:#94a3b8; margin:0 0 16px; font-size:0.9rem; }
    .card { background:#1e293b; padding:14px; border-radius:12px; box-shadow:0 10px 30px #0006; }
    img { max-width:92vw; max-height:70vh; border-radius:8px; display:block; background:#020617; }
    .controls { margin-top:14px; display:flex; gap:10px; justify-content:center; }
    button { background:#38bdf8; color:#0f172a; border:none; padding:10px 18px;
             border-radius:8px; font-weight:700; cursor:pointer; }
    button.off { background:#334155; color:#f8fafc; }
  </style>
</head>
<body>
  <h1>Haptic ESP32-CAM Live Preview</h1>
  <p>Check lens focus, orientation, and headset lighting</p>
  <div class="card">
    <img id="stream" alt="ESP32-CAM MJPEG Stream" />
    <div class="controls">
      <button onclick="fetch('/flash?on=1')">Flash LED ON</button>
      <button class="off" onclick="fetch('/flash?on=0')">Flash LED OFF</button>
    </div>
  </div>
  <script>
    document.getElementById('stream').src = 'http://' + window.location.hostname + ':81/stream';
  </script>
</body>
</html>
)rawliteral";

esp_err_t indexHandler(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, kIndexHtml, HTTPD_RESP_USE_STRLEN);
}

esp_err_t flashHandler(httpd_req_t* req) {
    char query[32] = {};
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char val[8] = {};
        if (httpd_query_key_value(query, "on", val, sizeof(val)) == ESP_OK) {
            digitalWrite(cam_config::kPinFlashLed, (val[0] == '1') ? HIGH : LOW);
        }
    }
    httpd_resp_set_type(req, "text/plain");
    return httpd_resp_send(req, "OK", 2);
}

esp_err_t streamHandler(httpd_req_t* req) {
    esp_err_t res = httpd_resp_set_type(req, kStreamContentType);
    if (res != ESP_OK) {
        return res;
    }

    char part_buf[64];
    while (true) {
        camera_fb_t* fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("[STREAM] Frame capture failed");
            res = ESP_FAIL;
            break;
        }

        res = httpd_resp_send_chunk(req, kStreamBoundary, strlen(kStreamBoundary));
        if (res == ESP_OK) {
            const int hlen = snprintf(part_buf, sizeof(part_buf), kStreamPartHdr,
                                      static_cast<unsigned>(fb->len));
            res = httpd_resp_send_chunk(req, part_buf, hlen);
        }
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(
                req, reinterpret_cast<const char*>(fb->buf), fb->len);
        }

        esp_camera_fb_return(fb);
        if (res != ESP_OK) {
            break;
        }
    }
    return res;
}

}  // namespace

bool CamStreamServer::begin() {
    pinMode(cam_config::kPinFlashLed, OUTPUT);
    digitalWrite(cam_config::kPinFlashLed, LOW);

    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(cam_config::kPreviewApSsid, cam_config::kPreviewApPass)) {
        Serial.println("[STREAM] ERROR: Failed to start Wi-Fi Access Point");
        return false;
    }

    httpd_config_t ui_cfg = HTTPD_DEFAULT_CONFIG();
    ui_cfg.server_port = 80;
    ui_cfg.ctrl_port = 32768;

    httpd_handle_t ui_server = nullptr;
    if (httpd_start(&ui_server, &ui_cfg) != ESP_OK) {
        Serial.println("[STREAM] ERROR: Failed to start HTTP UI server (port 80)");
        return false;
    }

    httpd_uri_t index_uri{};
    index_uri.uri = "/";
    index_uri.method = HTTP_GET;
    index_uri.handler = indexHandler;

    httpd_uri_t flash_uri{};
    flash_uri.uri = "/flash";
    flash_uri.method = HTTP_GET;
    flash_uri.handler = flashHandler;

    httpd_register_uri_handler(ui_server, &index_uri);
    httpd_register_uri_handler(ui_server, &flash_uri);

    // Run MJPEG stream on a dedicated port 81 server so /flash on port 80 is never blocked.
    httpd_config_t stream_cfg = HTTPD_DEFAULT_CONFIG();
    stream_cfg.server_port = 81;
    stream_cfg.ctrl_port = 32769;

    httpd_handle_t stream_server = nullptr;
    if (httpd_start(&stream_server, &stream_cfg) != ESP_OK) {
        Serial.println("[STREAM] ERROR: Failed to start MJPEG stream server (port 81)");
        return false;
    }

    httpd_uri_t stream_uri{};
    stream_uri.uri = "/stream";
    stream_uri.method = HTTP_GET;
    stream_uri.handler = streamHandler;

    httpd_register_uri_handler(stream_server, &stream_uri);

    Serial.println("============================================================");
    Serial.println("[STREAM] ESP32-CAM Live Video Preview Ready!");
    Serial.printf("[STREAM] 1. Connect Wi-Fi to SSID: %s  (Password: %s)\n",
                  cam_config::kPreviewApSsid, cam_config::kPreviewApPass);
    Serial.printf("[STREAM] 2. Open browser at: http://%s/\n",
                  WiFi.softAPIP().toString().c_str());
    Serial.println("============================================================");
    return true;
}

}  // namespace haptic

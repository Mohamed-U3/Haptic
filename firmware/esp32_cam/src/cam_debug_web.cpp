/**
 * @file cam_debug_web.cpp
 * @brief Implementation of the live Wi-Fi annotated MJPEG & detection telemetry web dashboard.
 */

#include "cam_debug_web.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <img_converters.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "haptic_protocol.h"

namespace haptic {

namespace {

struct LiveStatus {
    bool found = false;
    ObjectClass object = ObjectClass::kUnknown;
    uint8_t confidence = 0;
    uint8_t center_x = 128;
    uint32_t infer_ms = 0;
    uint32_t frame_num = 0;
    bool uart_ok = false;
};

SemaphoreHandle_t g_mutex = nullptr;
uint8_t* g_jpg_buf = nullptr;
size_t g_jpg_len = 0;
uint32_t g_jpg_seq = 0;
volatile int g_stream_clients = 0;
LiveStatus g_status{};

constexpr const char* kStreamContentType = "multipart/x-mixed-replace;boundary=hapticframe";
constexpr const char* kStreamBoundary = "\r\n--hapticframe\r\n";
constexpr const char* kStreamPartHdr = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

constexpr const char* kDashboardHtml = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>Haptic ESP32-CAM Vision Inspector</title>
  <style>
    :root { --bg:#0f172a; --card:#1e293b; --accent:#38bdf8; --green:#22c55e; --orange:#f97316; --muted:#94a3b8; }
    * { box-sizing:border-box; }
    body { margin:0; font-family:system-ui,-apple-system,sans-serif; background:var(--bg); color:#f8fafc;
           display:flex; flex-direction:column; align-items:center; padding:16px; }
    h1 { color:var(--accent); margin:0 0 4px; font-size:1.35rem; }
    .sub { color:var(--muted); margin:0 0 14px; font-size:0.85rem; text-align:center; }
    .wrap { display:flex; flex-wrap:wrap; gap:14px; justify-content:center; width:100%; max-width:860px; }
    .card { background:var(--card); border-radius:12px; padding:14px; box-shadow:0 10px 28px #0006; }
    .video-card { flex:1 1 320px; display:flex; flex-direction:column; align-items:center; }
    .video-card img { width:100%; max-width:420px; aspect-ratio:1/1; object-fit:contain;
                      border-radius:8px; background:#020617; }
    .info-card { flex:1 1 260px; display:flex; flex-direction:column; gap:10px; }
    .badge { padding:10px 12px; border-radius:8px; font-weight:700; text-align:center; font-size:1.1rem;
             background:#334155; color:#f8fafc; }
    .badge.person { background:#14532d; color:#86efac; }
    .badge.obstacle { background:#7c2d12; color:#fdba74; }
    .row { display:flex; justify-content:space-between; padding:6px 0; border-bottom:1px solid #334155; font-size:0.92rem; }
    .k { color:var(--muted); }
    .v { font-family:ui-monospace,Consolas,monospace; font-weight:600; }
    .btns { display:flex; gap:8px; margin-top:12px; width:100%; }
    button { flex:1; border:none; border-radius:8px; padding:10px; font-weight:700; cursor:pointer; }
    .btn-on { background:var(--accent); color:#0f172a; }
    .btn-off { background:#334155; color:#f8fafc; }
    .legend { font-size:0.8rem; color:var(--muted); margin-top:8px; text-align:center; }
  </style>
</head>
<body>
  <h1>Haptic ESP32-CAM Vision Inspector</h1>
  <p class="sub">Live ESP-DL Person CNN (Green) + Motion Obstacle (Orange) &rarr; UART to ESP32-S3</p>
  <div class="wrap">
    <div class="card video-card">
      <img id="stream" alt="Live Annotated Camera Feed" />
      <div class="legend">Vertical guides mark Left | Center | Right zones</div>
      <div class="btns">
        <button class="btn-on" onclick="fetch('/flash?on=1')">Flash LED ON</button>
        <button class="btn-off" onclick="fetch('/flash?on=0')">Flash LED OFF</button>
      </div>
    </div>
    <div class="card info-card">
      <div id="det-badge" class="badge">Scanning...</div>
      <div class="row"><span class="k">Object</span><span id="v-obj" class="v">---</span></div>
      <div class="row"><span class="k">Confidence</span><span id="v-conf" class="v">0%</span></div>
      <div class="row"><span class="k">Direction</span><span id="v-dir" class="v">---</span></div>
      <div class="row"><span class="k">Inference Time</span><span id="v-infer" class="v">0 ms</span></div>
      <div class="row"><span class="k">Frames Processed</span><span id="v-frames" class="v">0</span></div>
      <div class="row"><span class="k">UART &rarr; ESP32-S3</span><span id="v-uart" class="v">IDLE</span></div>
    </div>
  </div>
  <script>
    document.getElementById('stream').src = 'http://' + window.location.hostname + ':81/stream';
    async function pollStatus() {
      try {
        const r = await fetch('/status');
        const d = await r.json();
        const badge = document.getElementById('det-badge');
        if (d.found) {
          badge.textContent = d.object.toUpperCase() + ' (' + d.direction.toUpperCase() + ')';
          badge.className = 'badge ' + (d.object === 'person' ? 'person' : 'obstacle');
        } else {
          badge.textContent = 'CLEAR (No Detection)';
          badge.className = 'badge';
        }
        document.getElementById('v-obj').textContent = d.found ? d.object : 'none';
        document.getElementById('v-conf').textContent = d.found ? (d.confidence + '%') : '0%';
        document.getElementById('v-dir').textContent = d.found ? (d.direction + ' (x=' + d.x + ')') : '---';
        document.getElementById('v-infer').textContent = d.infer_ms + ' ms';
        document.getElementById('v-frames').textContent = d.frames;
        document.getElementById('v-uart').textContent = d.found ? (d.uart_ok ? 'SENT OK' : 'FAIL') : 'IDLE';
      } catch (e) {}
    }
    setInterval(pollStatus, 300);
    pollStatus();
  </script>
</body>
</html>
)rawliteral";

void setPixelRgb565(uint8_t* buf, int w, int h, int x, int y, uint16_t color) {
    if (x < 0 || x >= w || y < 0 || y >= h) {
        return;
    }
    const int idx = (y * w + x) * 2;
    buf[idx] = static_cast<uint8_t>(color >> 8);
    buf[idx + 1] = static_cast<uint8_t>(color & 0xFF);
}

void drawRectRgb565(uint8_t* buf, int w, int h, int x1, int y1, int x2, int y2, uint16_t color) {
    if (x1 > x2) { int t = x1; x1 = x2; x2 = t; }
    if (y1 > y2) { int t = y1; y1 = y2; y2 = t; }
    for (int t = 0; t < 2; ++t) {
        for (int x = x1; x <= x2; ++x) {
            setPixelRgb565(buf, w, h, x, y1 + t, color);
            setPixelRgb565(buf, w, h, x, y2 - t, color);
        }
        for (int y = y1; y <= y2; ++y) {
            setPixelRgb565(buf, w, h, x1 + t, y, color);
            setPixelRgb565(buf, w, h, x2 - t, y, color);
        }
    }
}

void drawSectorGuides(uint8_t* buf, int w, int h) {
    constexpr uint16_t kGuideColor = 0x39E7;  // Subtle slate gray
    const int x_left = w / 3;
    const int x_right = (2 * w) / 3;
    for (int y = 0; y < h; y += 6) {
        setPixelRgb565(buf, w, h, x_left, y, kGuideColor);
        setPixelRgb565(buf, w, h, x_right, y, kGuideColor);
    }
}

esp_err_t indexHandler(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, kDashboardHtml, HTTPD_RESP_USE_STRLEN);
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

esp_err_t statusHandler(httpd_req_t* req) {
    LiveStatus snap{};
    if (g_mutex && xSemaphoreTake(g_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        snap = g_status;
        xSemaphoreGive(g_mutex);
    }

    const char* dir_str = (snap.center_x < 85)    ? "left"
                          : (snap.center_x > 170) ? "right"
                                                  : "center";
    char json[200];
    snprintf(json, sizeof(json),
             "{\"found\":%s,\"object\":\"%s\",\"confidence\":%u,\"direction\":\"%s\","
             "\"x\":%u,\"infer_ms\":%lu,\"frames\":%lu,\"uart_ok\":%s}",
             snap.found ? "true" : "false",
             objectClassToString(snap.object),
             static_cast<unsigned>(snap.confidence),
             dir_str,
             static_cast<unsigned>(snap.center_x),
             static_cast<unsigned long>(snap.infer_ms),
             static_cast<unsigned long>(snap.frame_num),
             snap.uart_ok ? "true" : "false");

    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
}

esp_err_t streamHandler(httpd_req_t* req) {
    esp_err_t res = httpd_resp_set_type(req, kStreamContentType);
    if (res != ESP_OK) {
        return res;
    }

    g_stream_clients = g_stream_clients + 1;
    uint32_t last_sent_seq = 0;
    char part_buf[64];

    while (true) {
        uint8_t* frame_copy = nullptr;
        size_t frame_len = 0;

        if (g_mutex && xSemaphoreTake(g_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            if (g_jpg_buf && g_jpg_len > 0 && g_jpg_seq != last_sent_seq) {
                frame_copy = static_cast<uint8_t*>(malloc(g_jpg_len));
                if (frame_copy) {
                    memcpy(frame_copy, g_jpg_buf, g_jpg_len);
                    frame_len = g_jpg_len;
                    last_sent_seq = g_jpg_seq;
                }
            }
            xSemaphoreGive(g_mutex);
        }

        if (!frame_copy) {
            vTaskDelay(pdMS_TO_TICKS(25));
            continue;
        }

        res = httpd_resp_send_chunk(req, kStreamBoundary, strlen(kStreamBoundary));
        if (res == ESP_OK) {
            const int hlen = snprintf(part_buf, sizeof(part_buf), kStreamPartHdr,
                                      static_cast<unsigned>(frame_len));
            res = httpd_resp_send_chunk(req, part_buf, hlen);
        }
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, reinterpret_cast<const char*>(frame_copy), frame_len);
        }

        free(frame_copy);
        if (res != ESP_OK) {
            break;
        }
    }

    g_stream_clients = g_stream_clients - 1;
    return res;
}

}  // namespace

bool CamDebugWeb::begin() {
    pinMode(cam_config::kPinFlashLed, OUTPUT);
    digitalWrite(cam_config::kPinFlashLed, LOW);

    if (!g_mutex) {
        g_mutex = xSemaphoreCreateMutex();
    }

    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(cam_config::kDebugApSsid, cam_config::kDebugApPass)) {
        Serial.println("[WEB] ERROR: Failed to start Wi-Fi AP");
        return false;
    }

    // Port 80: Dashboard HTML, /status JSON, /flash LED
    httpd_config_t ui_cfg = HTTPD_DEFAULT_CONFIG();
    ui_cfg.server_port = 80;
    ui_cfg.ctrl_port = 32768;
    httpd_handle_t ui_server = nullptr;
    if (httpd_start(&ui_server, &ui_cfg) != ESP_OK) {
        Serial.println("[WEB] ERROR: Failed to start port 80 UI server");
        return false;
    }

    httpd_uri_t index_uri{};
    index_uri.uri = "/";
    index_uri.method = HTTP_GET;
    index_uri.handler = indexHandler;

    httpd_uri_t status_uri{};
    status_uri.uri = "/status";
    status_uri.method = HTTP_GET;
    status_uri.handler = statusHandler;

    httpd_uri_t flash_uri{};
    flash_uri.uri = "/flash";
    flash_uri.method = HTTP_GET;
    flash_uri.handler = flashHandler;

    httpd_register_uri_handler(ui_server, &index_uri);
    httpd_register_uri_handler(ui_server, &status_uri);
    httpd_register_uri_handler(ui_server, &flash_uri);

    // Port 81: Dedicated MJPEG video stream
    httpd_config_t stream_cfg = HTTPD_DEFAULT_CONFIG();
    stream_cfg.server_port = 81;
    stream_cfg.ctrl_port = 32769;
    httpd_handle_t stream_server = nullptr;
    if (httpd_start(&stream_server, &stream_cfg) != ESP_OK) {
        Serial.println("[WEB] ERROR: Failed to start port 81 MJPEG server");
        return false;
    }

    httpd_uri_t stream_uri{};
    stream_uri.uri = "/stream";
    stream_uri.method = HTTP_GET;
    stream_uri.handler = streamHandler;
    httpd_register_uri_handler(stream_server, &stream_uri);

    Serial.println("============================================================");
    Serial.println("[WEB] Live Detection Inspector Ready!");
    Serial.printf("[WEB] 1. Connect Wi-Fi to SSID: %s  (Password: %s)\n",
                  cam_config::kDebugApSsid, cam_config::kDebugApPass);
    Serial.printf("[WEB] 2. Open browser at: http://%s/\n",
                  WiFi.softAPIP().toString().c_str());
    Serial.println("============================================================");
    return true;
}

void CamDebugWeb::publishFrame(camera_fb_t* fb, const DetectionResult& result,
                               uint32_t infer_ms, uint32_t frame_num, bool uart_ok) {
    // Update live JSON telemetry unconditionally
    if (g_mutex && xSemaphoreTake(g_mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        g_status.found = result.found;
        g_status.object = result.object;
        g_status.confidence = result.confidence_pct;
        g_status.center_x = result.bbox_center_x;
        g_status.infer_ms = infer_ms;
        g_status.frame_num = frame_num;
        g_status.uart_ok = uart_ok;
        xSemaphoreGive(g_mutex);
    }

    // Only pay JPEG encoding cost when a browser is actively viewing /stream
    if (g_stream_clients <= 0 || !fb || !fb->buf || fb->format != PIXFORMAT_RGB565) {
        return;
    }

    const int w = static_cast<int>(fb->width);
    const int h = static_cast<int>(fb->height);
    drawSectorGuides(fb->buf, w, h);

    if (result.found && result.has_box) {
        // Green (0x07E0) for person, Orange (0xFD20) for motion/obstacle
        const uint16_t box_col = (result.object == ObjectClass::kPerson) ? 0x07E0 : 0xFD20;
        drawRectRgb565(fb->buf, w, h, result.box_x1, result.box_y1,
                       result.box_x2, result.box_y2, box_col);
    }

    uint8_t* encoded = nullptr;
    size_t encoded_len = 0;
    if (frame2jpg(fb, 75, &encoded, &encoded_len) && encoded && encoded_len > 0) {
        if (g_mutex && xSemaphoreTake(g_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            if (g_jpg_buf) {
                free(g_jpg_buf);
            }
            g_jpg_buf = encoded;
            g_jpg_len = encoded_len;
            ++g_jpg_seq;
            xSemaphoreGive(g_mutex);
        } else {
            free(encoded);
        }
    }
}

}  // namespace haptic

"""
Haptic ESP32-S3 Hardware Tester GUI.

Connects to the ESP32-S3 N16R8 headset hub over USB Serial (115200 bps)
and visualizes live telemetry for:
- 3x VL53L1X ToF sensors (Left 0x30, Center 0x31, Right 0x32)
- MPU6050 / MPU6500 IMU (0x68) & 4-state fall detector + live |a| sparkline
- ESP32-CAM UART detections & ESP-NOW link counters
- Interactive serial commands (SCAN, REINIT_TOF, RESET_FALL, TEST_ALERT)
"""

from collections import deque
import json
import math
import queue
import threading
import tkinter as tk
from tkinter import ttk
from tkinter.scrolledtext import ScrolledText

import serial
import serial.tools.list_ports

BG_DARK = "#0f172a"
BG_CARD = "#1e293b"
BG_INPUT = "#334155"
FG_TEXT = "#f8fafc"
FG_MUTED = "#94a3b8"
ACCENT = "#38bdf8"
GREEN = "#22c55e"
YELLOW = "#eab308"
ORANGE = "#f97316"
RED = "#ef4444"

ZONE_META = {
    0: ("CLEAR", GREEN),
    1: ("FAR", ACCENT),
    2: ("MEDIUM", YELLOW),
    3: ("NEAR", ORANGE),
    4: ("CRITICAL", RED),
}

FALL_META = {
    0: ("NORMAL", GREEN),
    1: ("FREE FALL!", YELLOW),
    2: ("IMPACT DETECTED", ORANGE),
    3: ("FALL CONFIRMED!", RED),
}

IMU_MODELS = {
    0x68: "MPU6050",
    0x70: "MPU6500",
    0x71: "MPU9250",
    0x73: "MPU9255",
    0x98: "MPU6050 clone",
}


def classify_distance(mm: int) -> int:
    if mm >= 65535 or mm > 2000:
        return 0
    if mm <= 400:
        return 4
    if mm <= 800:
        return 3
    if mm <= 1400:
        return 2
    return 1


class HapticTesterApp:
    def __init__(self, root: tk.Tk) -> None:
        self.root = root
        self.root.title("Haptic — ESP32-S3 Sensor & Hardware Tester")
        self.root.geometry("1060x760")
        self.root.minsize(920, 660)
        self.root.configure(bg=BG_DARK)

        self.ser: serial.Serial | None = None
        self.stop_event = threading.Event()
        self.rx_queue: queue.Queue[str] = queue.Queue()
        self.accel_history: deque[float] = deque([1.0] * 80, maxlen=80)

        self._build_ui()
        self._refresh_ports()
        self.root.after(40, self._process_queue)
        self.root.protocol("WM_DELETE_WINDOW", self._on_close)

    # ------------------------------------------------------------------ UI
    def _build_ui(self) -> None:
        # Top connection bar
        top = tk.Frame(self.root, bg=BG_CARD, padx=14, pady=10)
        top.pack(fill="x", padx=12, pady=(12, 8))

        tk.Label(
            top, text="HAPTIC ESP32-S3 TESTER", font=("Segoe UI", 14, "bold"),
            bg=BG_CARD, fg=ACCENT
        ).pack(side="left")

        right_ctrl = tk.Frame(top, bg=BG_CARD)
        right_ctrl.pack(side="right")

        tk.Label(right_ctrl, text="Port:", bg=BG_CARD, fg=FG_MUTED,
                 font=("Segoe UI", 10)).pack(side="left", padx=(0, 6))

        self.port_var = tk.StringVar()
        self.port_combo = ttk.Combobox(right_ctrl, textvariable=self.port_var, width=22, state="readonly")
        self.port_combo.pack(side="left", padx=(0, 6))

        tk.Button(
            right_ctrl, text="Refresh", command=self._refresh_ports,
            bg=BG_INPUT, fg=FG_TEXT, relief="flat", padx=10, pady=4, cursor="hand2"
        ).pack(side="left", padx=(0, 6))

        self.conn_btn = tk.Button(
            right_ctrl, text="Connect", command=self._toggle_connect,
            bg=GREEN, fg="#052e16", font=("Segoe UI", 10, "bold"),
            relief="flat", padx=14, pady=4, cursor="hand2"
        )
        self.conn_btn.pack(side="left")

        self.status_lbl = tk.Label(
            top, text="DISCONNECTED", bg=BG_CARD, fg=RED,
            font=("Segoe UI", 10, "bold"), padx=16
        )
        self.status_lbl.pack(side="right")

        # Main 2-column sensor area
        main = tk.Frame(self.root, bg=BG_DARK)
        main.pack(fill="both", expand=True, padx=12, pady=4)
        main.columnconfigure(0, weight=1)
        main.columnconfigure(1, weight=1)

        # ---- Left Column: 3x VL53L1X ToF Sensors ----
        tof_card = tk.Frame(main, bg=BG_CARD, padx=14, pady=12)
        tof_card.grid(row=0, column=0, sticky="nsew", padx=(0, 6), pady=(0, 8))

        tk.Label(
            tof_card, text="VL53L1X Time-of-Flight Sensors (I2C)",
            font=("Segoe UI", 11, "bold"), bg=BG_CARD, fg=FG_TEXT
        ).pack(anchor="w", pady=(0, 10))

        self.tof_widgets = []
        sensor_specs = [
            ("Left ToF", "0x30  |  XSHUT GPIO4"),
            ("Center ToF", "0x31  |  XSHUT GPIO5"),
            ("Right ToF", "0x32  |  XSHUT GPIO6"),
        ]
        for title, sub in sensor_specs:
            row = tk.Frame(tof_card, bg="#0f172a", padx=10, pady=8)
            row.pack(fill="x", pady=5)

            hdr = tk.Frame(row, bg="#0f172a")
            hdr.pack(fill="x")
            tk.Label(hdr, text=title, font=("Segoe UI", 10, "bold"),
                     bg="#0f172a", fg=FG_TEXT).pack(side="left")
            tk.Label(hdr, text=f"  ({sub})", font=("Segoe UI", 8),
                     bg="#0f172a", fg=FG_MUTED).pack(side="left")

            badge = tk.Label(hdr, text="OFFLINE", font=("Segoe UI", 8, "bold"),
                             bg=BG_INPUT, fg=FG_MUTED, padx=6, pady=1)
            badge.pack(side="right")

            val_row = tk.Frame(row, bg="#0f172a")
            val_row.pack(fill="x", pady=(4, 4))
            dist_lbl = tk.Label(val_row, text="--- mm", font=("Consolas", 15, "bold"),
                                bg="#0f172a", fg=FG_TEXT)
            dist_lbl.pack(side="left")
            zone_lbl = tk.Label(val_row, text="CLEAR", font=("Segoe UI", 9, "bold"),
                                bg="#0f172a", fg=GREEN)
            zone_lbl.pack(side="right")

            bar = tk.Canvas(row, height=14, bg=BG_INPUT, highlightthickness=0)
            bar.pack(fill="x")
            self.tof_widgets.append((badge, dist_lbl, zone_lbl, bar))

        # ---- Right Column: IMU + Fall Detection ----
        imu_card = tk.Frame(main, bg=BG_CARD, padx=14, pady=12)
        imu_card.grid(row=0, column=1, sticky="nsew", padx=(6, 0), pady=(0, 8))

        imu_hdr = tk.Frame(imu_card, bg=BG_CARD)
        imu_hdr.pack(fill="x", pady=(0, 8))
        tk.Label(
            imu_hdr, text="IMU & Fall Detection (I2C 0x68)",
            font=("Segoe UI", 11, "bold"), bg=BG_CARD, fg=FG_TEXT
        ).pack(side="left")
        self.imu_badge = tk.Label(
            imu_hdr, text="OFFLINE", font=("Segoe UI", 8, "bold"),
            bg=BG_INPUT, fg=FG_MUTED, padx=8, pady=2
        )
        self.imu_badge.pack(side="right")

        self.fall_banner = tk.Label(
            imu_card, text="FALL STATE: NORMAL", font=("Segoe UI", 12, "bold"),
            bg="#14532d", fg=FG_TEXT, pady=8
        )
        self.fall_banner.pack(fill="x", pady=(0, 8))

        vals_grid = tk.Frame(imu_card, bg=BG_CARD)
        vals_grid.pack(fill="x", pady=(0, 6))
        self.accel_lbl = tk.Label(
            vals_grid, text="Accel (g):   X=+0.00   Y=+0.00   Z=+1.00   |a|=1.00 g",
            font=("Consolas", 10), bg=BG_CARD, fg=FG_TEXT, anchor="w"
        )
        self.accel_lbl.pack(fill="x")
        self.gyro_lbl = tk.Label(
            vals_grid, text="Gyro (rad/s): X=+0.00   Y=+0.00   Z=+0.00",
            font=("Consolas", 10), bg=BG_CARD, fg=FG_MUTED, anchor="w"
        )
        self.gyro_lbl.pack(fill="x", pady=(2, 0))

        tk.Label(
            imu_card, text="Live |a| Magnitude (g) — dashed: Free-Fall 0.45g / Impact 2.8g",
            font=("Segoe UI", 8), bg=BG_CARD, fg=FG_MUTED
        ).pack(anchor="w", pady=(4, 2))

        self.spark = tk.Canvas(imu_card, height=110, bg="#0f172a", highlightthickness=0)
        self.spark.pack(fill="both", expand=True)

        # ---- Middle Strip: ESP32-CAM & ESP-NOW + Interactive Controls ----
        mid = tk.Frame(self.root, bg=BG_CARD, padx=14, pady=10)
        mid.pack(fill="x", padx=12, pady=(0, 8))

        self.cam_lbl = tk.Label(
            mid, text="ESP32-CAM (UART): No detections yet",
            font=("Consolas", 10), bg=BG_CARD, fg=FG_TEXT
        )
        self.cam_lbl.pack(side="left", padx=(0, 20))

        self.espnow_lbl = tk.Label(
            mid, text="ESP-NOW TX: OK=0  FAIL=0",
            font=("Consolas", 10), bg=BG_CARD, fg=ACCENT
        )
        self.espnow_lbl.pack(side="left")

        btns = tk.Frame(mid, bg=BG_CARD)
        btns.pack(side="right")

        for label, cmd, color in [
            ("Scan I2C Bus", "SCAN", ACCENT),
            ("Re-Init ToF", "REINIT_TOF", BG_INPUT),
            ("Reset Fall", "RESET_FALL", BG_INPUT),
            ("Test T-Watch Alert", "TEST_ALERT", ORANGE),
        ]:
            fg_col = "#0f172a" if color in (ACCENT, ORANGE) else FG_TEXT
            tk.Button(
                btns, text=label, command=lambda c=cmd: self._send_cmd(c),
                bg=color, fg=fg_col, font=("Segoe UI", 9, "bold"),
                relief="flat", padx=10, pady=4, cursor="hand2"
            ).pack(side="left", padx=3)

        # ---- Bottom Serial Console ----
        log_frame = tk.Frame(self.root, bg=BG_CARD, padx=12, pady=8)
        log_frame.pack(fill="both", expand=True, padx=12, pady=(0, 12))

        log_hdr = tk.Frame(log_frame, bg=BG_CARD)
        log_hdr.pack(fill="x", pady=(0, 4))
        tk.Label(
            log_hdr, text="ESP32-S3 Live Serial Log & I2C Scan Explanations",
            font=("Segoe UI", 10, "bold"), bg=BG_CARD, fg=FG_TEXT
        ).pack(side="left")
        tk.Button(
            log_hdr, text="Clear Log", command=self._clear_log,
            bg=BG_INPUT, fg=FG_TEXT, relief="flat", padx=8, pady=2, cursor="hand2"
        ).pack(side="right")

        self.log_box = ScrolledText(
            log_frame, height=11, bg="#0b1120", fg="#e2e8f0",
            font=("Consolas", 9), insertbackground=FG_TEXT, relief="flat", state="disabled"
        )
        self.log_box.pack(fill="both", expand=True)

    # -------------------------------------------------------------- Serial
    def _refresh_ports(self) -> None:
        ports = list(serial.tools.list_ports.comports())
        items = [f"{p.device} - {p.description}" for p in ports]
        self.port_combo["values"] = items
        if items:
            self.port_combo.current(0)
        else:
            self.port_var.set("")

    def _toggle_connect(self) -> None:
        if self.ser and self.ser.is_open:
            self._disconnect()
        else:
            self._connect()

    def _connect(self) -> None:
        sel = self.port_var.get()
        if not sel:
            self._append_log("[GUI] No COM port selected. Plug in ESP32-S3 and click Refresh.\n")
            return
        port_name = sel.split(" - ")[0].strip()
        try:
            self.ser = serial.Serial(port_name, 115200, timeout=0.1)
        except Exception as exc:
            self._append_log(f"[GUI] Failed to open {port_name}: {exc}\n")
            return

        self.stop_event.clear()
        threading.Thread(target=self._reader_loop, daemon=True).start()
        self.conn_btn.configure(text="Disconnect", bg=RED, fg=FG_TEXT)
        self.status_lbl.configure(text=f"CONNECTED ({port_name})", fg=GREEN)
        self._append_log(f"[GUI] Connected to {port_name} @ 115200 bps.\n")
        # Request an immediate explained I2C scan on connect
        self.root.after(400, lambda: self._send_cmd("SCAN"))

    def _disconnect(self) -> None:
        self.stop_event.set()
        if self.ser:
            try:
                self.ser.close()
            except Exception:
                pass
            self.ser = None
        self.conn_btn.configure(text="Connect", bg=GREEN, fg="#052e16")
        self.status_lbl.configure(text="DISCONNECTED", fg=RED)
        self._append_log("[GUI] Disconnected.\n")

    def _reader_loop(self) -> None:
        while not self.stop_event.is_set() and self.ser and self.ser.is_open:
            try:
                raw = self.ser.readline()
                if raw:
                    line = raw.decode("utf-8", errors="replace").strip()
                    if line:
                        self.rx_queue.put(line)
            except Exception as exc:
                self.rx_queue.put(f"[GUI] Serial read error: {exc}")
                break

    def _send_cmd(self, cmd: str) -> None:
        if not self.ser or not self.ser.is_open:
            self._append_log(f"[GUI] Not connected — cannot send '{cmd}'.\n")
            return
        try:
            self.ser.write((cmd + "\n").encode("utf-8"))
            self._append_log(f"[GUI -> S3] {cmd}\n")
        except Exception as exc:
            self._append_log(f"[GUI] Write failed: {exc}\n")

    # -------------------------------------------------------------- Update
    def _process_queue(self) -> None:
        for _ in range(40):
            try:
                line = self.rx_queue.get_nowait()
            except queue.Empty:
                break
            if line.startswith("TELEM:"):
                self._update_telemetry(line[6:])
            else:
                self._append_log(line + "\n")
        self.root.after(40, self._process_queue)

    def _update_telemetry(self, payload: str) -> None:
        try:
            data = json.loads(payload)
        except json.JSONDecodeError:
            return

        # 1. Update 3x VL53L1X ToF widgets
        dists = data.get("tof", [65535, 65535, 65535])
        oks = data.get("tof_ok", [0, 0, 0])
        for i in range(3):
            badge, dist_lbl, zone_lbl, bar = self.tof_widgets[i]
            online = bool(oks[i])
            mm = int(dists[i])
            if online:
                badge.configure(text="ONLINE", bg="#14532d", fg=GREEN)
                if mm >= 65535:
                    dist_lbl.configure(text="Out of range")
                else:
                    dist_lbl.configure(text=f"{mm} mm")
                z = classify_distance(mm)
                z_name, z_col = ZONE_META[z]
                zone_lbl.configure(text=z_name, fg=z_col)
                self._draw_distance_bar(bar, mm, z_col)
            else:
                badge.configure(text="OFFLINE", bg=BG_INPUT, fg=FG_MUTED)
                dist_lbl.configure(text="--- mm")
                zone_lbl.configure(text="N/A", fg=FG_MUTED)
                bar.delete("all")

        # 2. Update IMU & Fall Detector
        imu_ok = bool(data.get("imu_ok", 0))
        imu_id = int(data.get("imu_id", 0))
        if imu_ok:
            model = IMU_MODELS.get(imu_id, f"0x{imu_id:02X}")
            self.imu_badge.configure(text=f"ONLINE ({model})", bg="#14532d", fg=GREEN)
        else:
            self.imu_badge.configure(text="OFFLINE", bg=BG_INPUT, fg=FG_MUTED)

        ax, ay, az = float(data.get("ax", 0)), float(data.get("ay", 0)), float(data.get("az", 0))
        gx, gy, gz = float(data.get("gx", 0)), float(data.get("gy", 0)), float(data.get("gz", 0))
        mag = math.sqrt(ax * ax + ay * ay + az * az)
        self.accel_lbl.configure(
            text=f"Accel (g):    X={ax:+.2f}   Y={ay:+.2f}   Z={az:+.2f}   |a|={mag:.2f} g"
        )
        self.gyro_lbl.configure(
            text=f"Gyro (rad/s): X={gx:+.2f}   Y={gy:+.2f}   Z={gz:+.2f}"
        )
        self.accel_history.append(mag)
        self._draw_sparkline()

        fall_state = int(data.get("fall", 0))
        f_name, f_col = FALL_META.get(fall_state, ("UNKNOWN", FG_MUTED))
        bg_map = {0: "#14532d", 1: "#713f12", 2: "#7c2d12", 3: "#7f1d1d"}
        self.fall_banner.configure(text=f"FALL STATE: {f_name}", bg=bg_map.get(fall_state, BG_INPUT))

        # 3. Update ESP32-CAM & ESP-NOW
        cam_obj = data.get("cam_obj", "unknown")
        cam_conf = int(data.get("cam_conf", 0))
        cam_dir = data.get("cam_dir", "center")
        if cam_conf > 0:
            self.cam_lbl.configure(text=f"ESP32-CAM: {cam_obj} ({cam_conf}%) on {cam_dir}")
        self.espnow_lbl.configure(
            text=f"ESP-NOW TX: OK={data.get('espnow_ok', 0)}  FAIL={data.get('espnow_fail', 0)}"
        )

    def _draw_distance_bar(self, canvas: tk.Canvas, mm: int, color: str) -> None:
        canvas.delete("all")
        w = max(canvas.winfo_width(), 100)
        h = max(canvas.winfo_height(), 14)
        clamped = min(max(mm, 0), 2000) if mm < 65535 else 2000
        # Fuller bar = closer obstacle (more urgent)
        frac = 1.0 - (clamped / 2000.0)
        fill_w = max(4, int(w * frac)) if mm < 65535 else 0
        if fill_w > 0:
            canvas.create_rectangle(0, 0, fill_w, h, fill=color, outline="")

    def _draw_sparkline(self) -> None:
        c = self.spark
        c.delete("all")
        w = max(c.winfo_width(), 200)
        h = max(c.winfo_height(), 90)
        max_g = 4.0

        def y_for(g: float) -> float:
            clamped = min(max(g, 0.0), max_g)
            return h - 8 - (clamped / max_g) * (h - 16)

        # Threshold lines: 0.45g free-fall & 2.8g impact
        y_ff = y_for(0.45)
        y_imp = y_for(2.80)
        c.create_line(0, y_ff, w, y_ff, fill=YELLOW, dash=(4, 4))
        c.create_line(0, y_imp, w, y_imp, fill=RED, dash=(4, 4))

        pts = []
        n = len(self.accel_history)
        step = w / max(n - 1, 1)
        for idx, val in enumerate(self.accel_history):
            pts.extend([idx * step, y_for(val)])
        if len(pts) >= 4:
            c.create_line(*pts, fill=ACCENT, width=2, smooth=True)

    def _append_log(self, text: str) -> None:
        self.log_box.configure(state="normal")
        self.log_box.insert("end", text)
        self.log_box.see("end")
        self.log_box.configure(state="disabled")

    def _clear_log(self) -> None:
        self.log_box.configure(state="normal")
        self.log_box.delete("1.0", "end")
        self.log_box.configure(state="disabled")

    def _on_close(self) -> None:
        self._disconnect()
        self.root.destroy()


if __name__ == "__main__":
    root = tk.Tk()
    HapticTesterApp(root)
    root.mainloop()

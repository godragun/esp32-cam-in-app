# SafePath Camera Node — Bluetooth Edition

![SafePath ESP32-CAM Node](safepath_node.jpg)

The **SafePath Camera Node** is a resilient, offline-first smart camera built on the **AI-Thinker ESP32-CAM** platform. It captures JPEG photos on demand and sends them over **Classic Bluetooth Serial (SPP)**, designed for disaster-response and local emergency scenarios where internet access or router infrastructure is unavailable.

## 🚀 What it does

- **Bluetooth Photo Transfer**: Captures a JPEG photo and sends the raw image bytes over Classic Bluetooth Serial when it receives a `c` command.
- **BT Device Name**: Advertises as `SafePath-CAM-001` — pair with it from any phone or laptop.
- **Structured Protocol**: Uses a simple, reliable framing protocol (`SPIC,<len>` → JPEG bytes → `SPEND`) so receivers always know exactly where the image starts and ends.
- **PSRAM Safety**: Refuses to capture if PSRAM is missing, preventing memory crashes.

## ⚙️ How it works

### Boot Sequence
The firmware runs a carefully ordered boot sequence to avoid the ESP32's well-known memory fragmentation and brownout issues:

1. **Brownout Disable**: Immediately disables the brownout detector — the camera + Bluetooth radio draws heavy current spikes on boot.
2. **Camera Init FIRST**: The OV2640 camera sensor and its DMA buffers are initialized before anything else, because DMA requires large contiguous memory blocks that get fragmented if Bluetooth starts first.
3. **Bluetooth Serial**: Classic BT SPP starts after the camera, using the remaining heap (~60KB+ free).

> **Why no WiFi?** The ESP32 cannot reliably run Classic Bluetooth Serial (SPP) + WiFi SoftAP + Camera DMA + HTTP Server simultaneously. The combined memory footprint exceeds the ESP32's ~520KB of SRAM, causing FreeRTOS queue allocation crashes. This firmware uses Bluetooth-only, matching the proven pattern from [arnaud162's reference implementation](https://github.com/arnaud162/Esp32cam_imageTroughBluetooth_Android).

### Bluetooth Photo Protocol

When a paired device sends a line starting with `c` (followed by newline), the ESP32-CAM responds with:

```
SPIC,<byte_length>\n
<raw JPEG bytes>
\nSPEND\n
```

| Step | Data | Description |
|------|------|-------------|
| 1 | `SPIC,12345\n` | Header — "SafePath Image Capture", comma, byte count |
| 2 | `(raw bytes)` | The actual JPEG image data |
| 3 | `\nSPEND\n` | Footer — marks the end of the image transfer |

If capture fails, the device sends `capture-failed\n` instead.

### Camera Configuration

| Setting | Value |
|---------|-------|
| Board | AI-Thinker ESP32-CAM |
| Sensor | OV2640 |
| Pixel Format | JPEG |
| Frame Size | QVGA (320×240) |
| JPEG Quality | 12 |
| Frame Buffers | 1 |
| Grab Mode | `CAMERA_GRAB_WHEN_EMPTY` |
| Frame Buffer Location | PSRAM (if available) |

## 🏗️ Architecture

```mermaid
graph TD
    subgraph ESP32-CAM Node
        Core[ESP32 FreeRTOS Core]
        CAM[OV2640 Camera Sensor]
        BT[Classic Bluetooth Serial SPP]

        Core --> CAM
        Core --> BT
        CAM -->|JPEG frame buffer| BT
    end

    subgraph Client Device
        App[SafePath Mobile App]
    end

    App -->|Sends 'c' command| BT
    BT -->|SPIC header + JPEG + SPEND| App
```

## 📦 What's included

| File | Description |
|------|-------------|
| `CameraWebServeritsownwifi.ino` | Main Arduino sketch — camera init, Bluetooth Serial, photo capture & transfer |
| `app_httpd.cpp` | Legacy HTTP server code (kept for `setupLedFlash` utility; web server is not started) |
| `camera_pins.h` | Hardware pin definitions for various ESP32-CAM boards (pre-configured for AI-Thinker) |
| `camera_index.h` | Embedded web UI assets (legacy, not used in Bluetooth-only mode) |
| `partitions.csv` | Custom `huge_app` partition table for the 4MB flash |

## 🛠️ Setup & Flashing

### Hardware Requirements
- AI-Thinker ESP32-CAM Module
- FTDI Programmer (USB-to-Serial, for flashing)
- 5V power supply (stable power is critical to avoid brownout resets)

### Arduino IDE Settings

| Setting | Value |
|---------|-------|
| Board | `AI Thinker ESP32-CAM` |
| Partition Scheme | `Huge APP (3MB No OTA / 1MB SPIFFS)` |
| PSRAM | `Enabled` |
| Upload Speed | `115200` |

### Flashing Steps
1. Open the project in the **Arduino IDE**.
2. Configure the board settings as shown above.
3. Connect `IO0` to `GND`, then reset the board to enter flash mode.
4. Click **Upload**.
5. Remove the `IO0` jumper and reset the board to run the firmware.

### Expected Serial Output
```
--- SETUP STARTING ---
PSRAM found!
Initializing camera...
Camera initialized successfully.
Starting Bluetooth Serial...
Bluetooth device "SafePath-CAM-001" started. You can pair it now!

================================
SafePath Camera Node
Node ID: SP-CAM-001
BT Name: SafePath-CAM-001
Camera: READY
BT Serial: READY
================================
--- SETUP COMPLETE ---
```

## 📱 Connecting & Capturing

1. **Pair** your phone/laptop's Bluetooth to `SafePath-CAM-001`.
2. Open a **Bluetooth Serial Terminal** app (e.g., "Serial Bluetooth Terminal" on Android).
3. Connect to `SafePath-CAM-001`.
4. Send `c` (followed by Enter/newline).
5. The ESP32-CAM will capture a photo and send back the framed JPEG data.

## ⚠️ Troubleshooting

| Symptom | Cause | Fix |
|---------|-------|-----|
| Boot loop / Core dump | Brownout or insufficient power | Use a stable 5V supply, not just USB from laptop |
| `Camera init FAILED` | Loose ribbon cable or bad sensor | Reseat the camera ribbon cable firmly |
| `PSRAM not found` | PSRAM not enabled in IDE | Go to Tools → PSRAM → Enable |
| Bluetooth not visible | Wrong partition scheme | Must use `Huge APP (3MB No OTA / 1MB SPIFFS)` |
| `capture-failed` | Camera hardware issue | Power cycle the board, check ribbon cable |

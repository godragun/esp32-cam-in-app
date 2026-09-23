# SafePath Camera Node

![SafePath ESP32-CAM Node](safepath_node.jpg)

This project transforms the standard ESP32 `CameraWebServer` into a **SafePath Disaster-Response Camera Node**.

## Features

- **Completely Offline**: Runs entirely on its own internal Wi-Fi Access Point (AP) without needing a router or internet connection.
- **BLE Discovery**: Broadcasts its presence over Bluetooth Low Energy (BLE) so mobile apps can discover nearby camera nodes automatically.
- **Image Serving**: Exposes a direct `/capture` endpoint to deliver standard JPEG images.
- **JSON Status**: Offers an `/info` endpoint with telemetry, uptime, free heap, and node configuration data.

## Usage

1. Flash the ESP32-CAM with the `CameraWebServeritsownwifi.ino` sketch using Arduino IDE (ensure you have the right board definitions and partition scheme for BLE + WiFi).
2. The device will begin advertising via BLE under the name `SafePath-CAM-001`.
3. Connect your phone's Wi-Fi directly to the AP `SafePath-CAM-001` (Password: `SafePath123`).
4. Access `http://192.168.4.1/capture` to take a picture, or `http://192.168.4.1/info` to view node health and status.

## Architecture & Configuration

The configuration parameters (like node ID, passwords) are easily accessible at the top of the main sketch file:

```cpp
const char* SAFE_PATH_NODE_ID = "SP-CAM-001";
const char* SAFE_PATH_DEVICE_NAME = "SafePath-CAM-001";
const char* SAFE_PATH_WIFI_PASS = "SafePath123";
```

*Designed to be a resilient, self-hosted smart camera node for disaster relief scenarios.*

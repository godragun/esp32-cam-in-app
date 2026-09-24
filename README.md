# SafePath Camera Node

![SafePath ESP32-CAM Node](safepath_node.jpg)

The **SafePath Camera Node** is a highly resilient, offline-first smart camera built on the ESP32-CAM platform. It is designed for disaster-response and local emergency scenarios where internet access or router infrastructure is unavailable.

## 🚀 What it does now
This device acts as an independent survival node:
- **Autonomous Wi-Fi Network**: It creates its own open Wi-Fi network (`SafePath-CAM-001`) that anyone can connect to without a password.
- **BLE Beaconing**: It broadcasts its presence over Bluetooth Low Energy (BLE), advertising its node ID, IP address, and network details in a JSON payload to nearby devices.
- **Offline Camera Streaming**: It serves a live video stream and JPEG captures directly to connected devices via an embedded HTTP web server.
- **Health & Telemetry**: Exposes an `/info` endpoint that returns real-time diagnostics (uptime, free heap memory, MAC address, and camera configuration).

## ⚙️ How it works
The firmware runs a heavily optimized boot sequence to allow the ESP32 to concurrently run the memory-heavy **Bluetooth Stack**, the **Wi-Fi Access Point**, and the **Camera DMA buffers** without crashing:
1. **Wi-Fi Boot**: Bootstraps the LwIP network interface first, grabbing contiguous DRAM to spin up an AP.
2. **BLE Initialization**: Starts the Bluedroid BLE stack and spins up a GATT server to broadcast its node ID and connection instructions.
3. **Camera Initialization**: Initializes the OV2640 camera with a low-memory profile (`SVGA`, 1 framebuffer) to conserve DMA-capable memory, allowing all three modules to coexist peacefully.
4. **HTTP Server**: Launches an asynchronous HTTP server on port 80 for streaming and `/capture` endpoints.

## 🏗️ Architecture

The system is composed of the ESP32 acting as a monolithic server offering multiple wireless interfaces. Mobile apps communicate out-of-band via BLE to discover the Wi-Fi credentials, automatically join the network, and pull the video feed.

```mermaid
graph TD
    subgraph ESP32-CAM Node
        Core[ESP32 FreeRTOS Core]
        BLE[BLE GATT Server]
        WIFI[Wi-Fi Access Point]
        HTTP[HTTP Web Server]
        CAM[OV2640 Camera Sensor]
        
        Core --> BLE
        Core --> WIFI
        Core --> CAM
        WIFI --> HTTP
        CAM --> HTTP
    end
    
    subgraph Client Device
        App[SafePath Mobile App]
        Browser[Web Browser]
    end
    
    BLE -.->|1. Advertises Network JSON| App
    App -.->|2. Connects to AP| WIFI
    App -->|3. Fetches Stream| HTTP
    Browser -->|Fetches Stream| HTTP
```

## 📦 What's included
- `CameraWebServeritsownwifi.ino`: The main Arduino sketch containing the boot sequence, Wi-Fi AP logic, and BLE GATT server implementation.
- `app_httpd.cpp`: The highly customized HTTP server handling video streaming, JSON health stats, and camera controls.
- `camera_pins.h`: Hardware pin definitions for various ESP32-CAM board models (pre-configured for the AI-Thinker model).
- `partitions.csv`: A custom `huge_app` partition table mapping to allow this massive binary to fit into the 4MB flash.

## 🛠️ How to work with this (Usage & Setup)

### Hardware Requirements
- AI-Thinker ESP32-CAM Module
- FTDI Programmer (for flashing)

### Installation & Flashing
1. Open the project in the **Arduino IDE**.
2. Go to **Tools > Board** and select `AI Thinker ESP32-CAM`.
3. Go to **Tools > Partition Scheme** and select `Huge APP (3MB No OTA/1MB SPIFFS)`. *(Crucial for BLE + Wi-Fi)*
4. Ensure PSRAM is Enabled in the tools menu.
5. Connect `IO0` to `GND`, reset the board, and hit **Upload**.
6. Remove the jumper wire and reset the board again to run the firmware.

### Connecting to the Node
1. Scan for Bluetooth devices using a BLE scanner (like nRF Connect) or the SafePath App to discover `SafePath-CAM-001`.
2. Connect your phone's Wi-Fi to the **SafePath-CAM-001** network (No password required).
3. Open a browser and navigate to `http://192.168.4.1` for the full camera interface.
4. For raw images, go to `http://192.168.4.1/capture`.
5. For telemetry, go to `http://192.168.4.1/info`.

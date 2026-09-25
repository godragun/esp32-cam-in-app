#include "esp_camera.h"
#include "Arduino.h"
#include "soc/soc.h"           // Disable brownout problems
#include "soc/rtc_cntl_reg.h"  // Disable brownout problems
#include "driver/rtc_io.h"
#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to enable it
#endif

#if !defined(CONFIG_BT_SPP_ENABLED)
#error Serial Bluetooth not available or not enabled. It is only available for the ESP32 chip.
#endif

BluetoothSerial SerialBT;

// ===========================
// SafePath Configuration
// ===========================
const char* SAFE_PATH_NODE_ID = "SP-CAM-001";
const char* SAFE_PATH_DEVICE_NAME = "SafePath-CAM-001";

// ===================
// Select camera model
// ===================
#define CAMERA_MODEL_AI_THINKER // Has PSRAM
#include "camera_pins.h"

bool cameraOk = false;

void setupLedFlash(int pin);
void setup() {
  // Disable brownout detector — camera + BT draws a lot of current
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  Serial.begin(115200);
  delay(1000);
  Serial.setDebugOutput(true);
  Serial.println();
  Serial.println("--- SETUP STARTING ---");

  // ========================================
  // STEP 1: Initialize Camera FIRST
  // Camera DMA needs contiguous memory before anything fragments the heap.
  // ========================================
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.frame_size = FRAMESIZE_QVGA;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  config.jpeg_quality = 12;
  config.fb_count = 1;

  if (psramFound()) {
    Serial.println("PSRAM found!");
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    Serial.println("Error: PSRAM not found! Photos will NOT be sent over Bluetooth.");
    config.fb_location = CAMERA_FB_IN_DRAM;
  }

  Serial.println("Initializing camera...");
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init FAILED with error 0x%x\n", err);
    cameraOk = false;
  } else {
    Serial.println("Camera initialized successfully.");
    cameraOk = true;

    sensor_t * s = esp_camera_sensor_get();
    if (s != NULL) {
      if (s->id.PID == OV3660_PID) {
        s->set_vflip(s, 1);
        s->set_brightness(s, 1);
        s->set_saturation(s, -2);
      }
      s->set_framesize(s, FRAMESIZE_QVGA);
    }
  }

#if defined(LED_GPIO_NUM)
  setupLedFlash(LED_GPIO_NUM);
#endif

  delay(500);

  // ========================================
  // STEP 2: Start Bluetooth Serial
  // ========================================
  Serial.println("Starting Bluetooth Serial...");
  SerialBT.begin("SafePath-CAM-001");
  Serial.printf("Bluetooth device \"%s\" started. You can pair it now!\n", "SafePath-CAM-001");

  delay(500);

  // ========================================
  // Print status summary
  // ========================================
  Serial.println("");
  Serial.println("================================");
  Serial.println("SafePath Camera Node");
  Serial.print("Node ID: ");
  Serial.println(SAFE_PATH_NODE_ID);
  Serial.print("BT Name: ");
  Serial.println("SafePath-CAM-001");
  Serial.print("Camera: ");
  Serial.println(cameraOk ? "READY" : "FAILED");
  Serial.println("BT Serial: READY");
  Serial.print("Free heap: ");
  Serial.println(ESP.getFreeHeap());
  Serial.println("================================");
  Serial.println("--- SETUP COMPLETE ---");
}

void loop() {
  // ========================================
  // Handle Bluetooth commands
  // ========================================
  if (SerialBT.available()) {
    String line = SerialBT.readStringUntil('\n');
    line.trim();

    if (line.length() > 0 && line[0] == 'c') {
      Serial.println("BT command received: capture photo");

      if (!psramFound()) {
        Serial.println("Error: PSRAM missing, do not send");
        SerialBT.print("capture-failed\n");
      } else if (!cameraOk) {
        Serial.println("Error: Camera not initialized");
        SerialBT.print("capture-failed\n");
      } else {
        camera_fb_t * fb = esp_camera_fb_get();
        if (!fb) {
          Serial.println("Camera capture failed");
          SerialBT.print("capture-failed\n");
        } else {
          Serial.printf("Photo captured! Size: %u bytes\n", fb->len);

          // Send header: SPIC,<byte length>\n
          SerialBT.print("SPIC,");
          SerialBT.print(fb->len);
          SerialBT.print("\n");

          // Send raw JPEG bytes
          SerialBT.write(fb->buf, fb->len);

          // Send footer
          SerialBT.print("\nSPEND\n");

          Serial.println("Photo sent over Bluetooth.");
          esp_camera_fb_return(fb);
        }
      }
    }
  }

  delay(20);
}


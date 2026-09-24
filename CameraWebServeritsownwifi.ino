#include "esp_camera.h"
#include <WiFi.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

// ===========================
// SafePath Configuration
// ===========================
const char* SAFE_PATH_NODE_ID = "SP-CAM-001";
const char* SAFE_PATH_DEVICE_NAME = "SafePath-CAM-001";
const char* SAFE_PATH_WIFI_PASS = "SafePath123";

#define BLE_SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define BLE_CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;
bool deviceConnected = false;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println(">>> BLE Client CONNECTED!");
    };

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println(">>> BLE Client DISCONNECTED!");
      // Restart advertising so another phone can discover it
      BLEDevice::startAdvertising();
      Serial.println(">>> BLE ADVERTISING Restarted.");
    }
};

void startBLE() {
  Serial.println("Initializing BLE Device...");
  BLEDevice::init(SAFE_PATH_DEVICE_NAME);
  
  Serial.println("Creating BLE Server...");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  Serial.println("Creating BLE Service...");
  BLEService *pService = pServer->createService(BLE_SERVICE_UUID);

  Serial.println("Creating BLE Characteristic...");
  pCharacteristic = pService->createCharacteristic(
                      BLE_CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ
                    );

  // Set the info in the characteristic
  char bleData[128];
  snprintf(bleData, sizeof(bleData), "{\"nodeId\":\"%s\",\"nodeType\":\"CAMERA\",\"wifiSsid\":\"%s\",\"wifiIp\":\"192.168.4.1\"}", 
           SAFE_PATH_NODE_ID, SAFE_PATH_DEVICE_NAME);
  pCharacteristic->setValue(bleData);

  Serial.println("Starting BLE Service...");
  pService->start();
  
  Serial.println("Configuring BLE Advertising...");
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(BLE_SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);  
  pAdvertising->setMinPreferred(0x12);
  
  Serial.println("Starting BLE Advertising...");
  BLEDevice::startAdvertising();
  Serial.println("BLE Started successfully!");
}

//
// WARNING!!! PSRAM IC required for UXGA resolution and high JPEG quality
//            Ensure ESP32 Wrover Module or other board with PSRAM is selected
//            Partial images will be transmitted if image exceeds buffer size
//
//            You must select partition scheme from the board menu that has at least 3MB APP space.
//            Face Recognition is DISABLED for ESP32 and ESP32-S2, because it takes up from 15 
//            seconds to process single frame. Face Detection is ENABLED if PSRAM is enabled as well

// ===================
// Select camera model
// ===================
//#define CAMERA_MODEL_WROVER_KIT // Has PSRAM
//#define CAMERA_MODEL_ESP_EYE // Has PSRAM
//#define CAMERA_MODEL_ESP32S3_EYE // Has PSRAM
//#define CAMERA_MODEL_M5STACK_PSRAM // Has PSRAM
//#define CAMERA_MODEL_M5STACK_V2_PSRAM // M5Camera version B Has PSRAM
//#define CAMERA_MODEL_M5STACK_WIDE // Has PSRAM
//#define CAMERA_MODEL_M5STACK_ESP32CAM // No PSRAM
//#define CAMERA_MODEL_M5STACK_UNITCAM // No PSRAM
#define CAMERA_MODEL_AI_THINKER // Has PSRAM
//#define CAMERA_MODEL_TTGO_T_JOURNAL // No PSRAM
//#define CAMERA_MODEL_XIAO_ESP32S3 // Has PSRAM
// ** Espressif Internal Boards **
//#define CAMERA_MODEL_ESP32_CAM_BOARD
//#define CAMERA_MODEL_ESP32S2_CAM_BOARD
//#define CAMERA_MODEL_ESP32S3_CAM_LCD
//#define CAMERA_MODEL_DFRobot_FireBeetle2_ESP32S3 // Has PSRAM
//#define CAMERA_MODEL_DFRobot_Romeo_ESP32S3 // Has PSRAM
#include "camera_pins.h"

// ===========================
// Enter your WiFi credentials (Legacy vars kept for compatibility)
// ===========================
const char* ssid = SAFE_PATH_DEVICE_NAME;
const char* password = SAFE_PATH_WIFI_PASS;

void startCameraServer();
void setupLedFlash(int pin);

void setup() {
  Serial.begin(115200);
  delay(2000); // Give the Serial Monitor time to connect!
  Serial.setDebugOutput(true);
  Serial.println();
  Serial.println("--- SETUP STARTING ---");

  Serial.println("Configuring Access Point...");
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  
  if(!WiFi.softAP(ssid)) {
    Serial.println("Failed to start AP");
    while (true) {
      delay(1000); // stop here if AP failed
    }
  }

  // Set AP IP Address
  IPAddress local_ip(192,168,4,1);
  IPAddress gateway(192,168,4,1);
  IPAddress subnet(255,255,255,0);
  WiFi.softAPConfig(local_ip, gateway, subnet);
  delay(500);
  Serial.println("Access Point started");
  
  // Initialize BLE SECOND
  Serial.println("Starting BLE early...");
  startBLE();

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
  config.frame_size = FRAMESIZE_SVGA; // Reduced from UXGA to save DRAM DMA buffers
  config.pixel_format = PIXFORMAT_JPEG; // for streaming
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 12;
  config.fb_count = 1;
  
  if(config.pixel_format == PIXFORMAT_JPEG){
    if(psramFound()){
      config.jpeg_quality = 10;
      config.fb_count = 1; // Reduced from 2 to save PSRAM/DRAM
      config.frame_size = FRAMESIZE_SVGA; // Reduced from UXGA
      config.grab_mode = CAMERA_GRAB_LATEST;
    } else {
      config.frame_size = FRAMESIZE_VGA; // Reduced from SVGA
      config.fb_location = CAMERA_FB_IN_DRAM;
    }
  } else {
    // Best option for face detection/recognition
    config.frame_size = FRAMESIZE_240X240;
#if CONFIG_IDF_TARGET_ESP32S3
    config.fb_count = 2;
#endif
  }

#if defined(CAMERA_MODEL_ESP_EYE)
  pinMode(13, INPUT_PULLUP);
  pinMode(14, INPUT_PULLUP);
#endif

  Serial.println("Initializing camera...");
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    return;
  }
  Serial.println("Camera initialized successfully.");

  sensor_t * s = esp_camera_sensor_get();
  // initial sensors are flipped vertically and colors are a bit saturated
  if (s->id.PID == OV3660_PID) {
    s->set_vflip(s, 1); // flip it back
    s->set_brightness(s, 1); // up the brightness just a bit
    s->set_saturation(s, -2); // lower the saturation
  }
  // drop down frame size for higher initial frame rate
  if(config.pixel_format == PIXFORMAT_JPEG){
    s->set_framesize(s, FRAMESIZE_QVGA);
  }

#if defined(CAMERA_MODEL_M5STACK_WIDE) || defined(CAMERA_MODEL_M5STACK_ESP32CAM)
  s->set_vflip(s, 1);
  s->set_hmirror(s, 1);
#endif

#if defined(CAMERA_MODEL_ESP32S3_EYE)
  s->set_vflip(s, 1);
#endif

// Setup LED FLash if LED pin is defined in camera_pins.h
#if defined(LED_GPIO_NUM)
  setupLedFlash(LED_GPIO_NUM);
#endif

  IPAddress actualIP = WiFi.softAPIP();

  
  Serial.println("Starting camera server...");
  startCameraServer();
  
  delay(1000);  // Give server time to start

  Serial.println("");
  Serial.println("================================");
  Serial.println("SafePath Camera Node");
  Serial.print("Node ID: ");
  Serial.println(SAFE_PATH_NODE_ID);
  Serial.print("BLE Name: ");
  Serial.println(SAFE_PATH_DEVICE_NAME);
  Serial.print("WiFi SSID: ");
  Serial.println(SAFE_PATH_DEVICE_NAME);
  Serial.print("WiFi IP: ");
  Serial.println(actualIP);
  Serial.println("Camera: READY");
  Serial.println("BLE: ADVERTISING");
  Serial.println("HTTP: READY");
  Serial.println("================================");
  Serial.println("================================");
}

void loop() {
  // Monitor connections
  static uint8_t lastStationCount = 0;
  uint8_t currentStationCount = WiFi.softAPgetStationNum();
  
  // Alert when a device connects or disconnects
  if (currentStationCount != lastStationCount) {
    Serial.println("");
    Serial.println("*** CONNECTION CHANGE DETECTED ***");
    Serial.print("Connected stations: ");
    Serial.println(currentStationCount);
    if (currentStationCount > lastStationCount) {
      Serial.print(">>> Device CONNECTED! You can now access http://");
      Serial.println(WiFi.softAPIP());
    } else {
      Serial.println(">>> Device DISCONNECTED");
    }
    Serial.println("**********************************");
    lastStationCount = currentStationCount;
  }
  
  // Print status every 30 seconds
  static unsigned long lastStatus = 0;
  if (millis() - lastStatus > 30000) {
    lastStatus = millis();
    Serial.println("");
    Serial.println("=== Status Update ===");
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());
    Serial.print("AP SSID: ");
    Serial.println(ssid);
    Serial.print("Connected stations: ");
    Serial.println(currentStationCount);
    if (currentStationCount == 0) {
      Serial.println(">>> NO DEVICE CONNECTED!");
      Serial.print(">>> Please connect your phone/computer to WiFi: ");
      Serial.println(ssid);
    }
    Serial.println("====================");
  }
  delay(1000);
}

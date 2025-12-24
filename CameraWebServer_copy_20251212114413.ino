#include "esp_camera.h"
#include <WiFi.h>
// ===========================
// Select camera model in board_config.h
// ===========================
#include "board_config.h"

// ===========================
// Enter your WiFi credentials
// ===========================
#include "camera_pins.h"

const char* ssid = "Mine";
const char* password = "meetac77";

WiFiServer server(80);

//
// STREAM FUNCTION
//
void streamCamera(WiFiClient client) {
  camera_fb_t *fb = NULL;

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: multipart/x-mixed-replace; boundary=frame");
  client.println("Cache-Control: no-cache");
  client.println("Pragma: no-cache");
  client.println("Connection: close");
  client.println();

  while (client.connected()) {
    fb = esp_camera_fb_get();
    if (!fb) continue;

    client.println("--frame");
    client.println("Content-Type: image/jpeg");
    client.print("Content-Length: ");
    client.println(fb->len);
    client.println();
    client.write(fb->buf, fb->len);
    client.println();

    esp_camera_fb_return(fb);
    delay(15);
  }
}

//
// SETUP
//
void setup() {
  Serial.begin(115200);
  Serial.println();

  //
  // CAMERA CONFIG (AI THINKER)
  //
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;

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

  //
  // FIXED QUALITY: 1280 × 720 (HD)
  //
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_HD;     // 1280 × 720
  config.jpeg_quality = 10;
  config.fb_count = psramFound() ? 2 : 1;

  //
  // INIT CAMERA
  //
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed 0x%x\n", err);
    return;
  }

  //
  // FIXED FLASHLIGHT INTENSITY = 125
  //
  pinMode(4, OUTPUT);
  // ledcSetup(1, 5000, 8);    // 8-bit PWM
  // ledcAttachPin(4, 1);
  ledcWrite(1, 125);        // LED brightness fixed

  //
  // WIFI
  //
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }

  Serial.println("\nCONNECTED!");
  Serial.print("STREAM URL: http://");
  Serial.println(WiFi.localIP());

  server.begin();
}

//
// LOOP
//
void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  while (!client.available()) delay(1);
  client.readStringUntil('\r'); // ignore request

  streamCamera(client);   // always stream directly
  client.stop();
}
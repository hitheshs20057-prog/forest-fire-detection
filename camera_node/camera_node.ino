// ESP32-CAM (AI Thinker): photo -> AI vision API -> Telegram fire alert
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "esp_camera.h"
#include "mbedtls/base64.h"
#include "config.h"

const unsigned long CHECK_EVERY_MS = 15000;
const unsigned long ALERT_GAP_MS = 5UL * 60UL * 1000UL;  // one alert per 5 minutes
unsigned long lastCheck = 0, lastAlert = 0;
bool alerted = false;

bool startCamera() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = 5;   c.pin_d1 = 18;  c.pin_d2 = 19;  c.pin_d3 = 21;
  c.pin_d4 = 36;  c.pin_d5 = 39;  c.pin_d6 = 34;  c.pin_d7 = 35;
  c.pin_xclk = 0; c.pin_pclk = 22; c.pin_vsync = 25; c.pin_href = 23;
  c.pin_sccb_sda = 26; c.pin_sccb_scl = 27;
  c.pin_pwdn = 32; c.pin_reset = -1;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_QVGA;
  c.jpeg_quality = 12;
  c.fb_count = 1;
  return esp_camera_init(&c) == ESP_OK;
}

String photoAsBase64() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return "";
  size_t need = 0, len = 0;
  mbedtls_base64_encode(nullptr, 0, &need, fb->buf, fb->len);
  unsigned char *out = (unsigned char *)malloc(need + 1);
  String text;
  if (out && mbedtls_base64_encode(out, need, &len, fb->buf, fb->len) == 0) {
    out[len] = 0;
    text = (char *)out;
  }
  free(out);
  esp_camera_fb_return(fb);
  return text;
}

bool fireInPhoto(const String &photo) {
  WiFiClientSecure client;
  client.setInsecure();  // prototype only: add the server's root certificate for real use
  HTTPClient http;
  if (!http.begin(client, AI_URL)) return false;
  http.setTimeout(20000);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + AI_KEY);
  String body = String("{\"model\":\"") + AI_MODEL +
    "\",\"messages\":[{\"role\":\"user\",\"content\":["
    "{\"type\":\"text\",\"text\":\"Is there fire or smoke in this photo? Reply only FIRE_YES or FIRE_NO.\"},"
    "{\"type\":\"image_url\",\"image_url\":{\"url\":\"data:image/jpeg;base64," + photo + "\"}}]}]}";
  int code = http.POST(body);
  String reply = code == 200 ? http.getString() : "";
  http.end();
  Serial.printf("AI API status: %d\n", code);
  return reply.indexOf("FIRE_YES") >= 0;
}

bool sendTelegram(const char *message) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  if (!http.begin(client, String("https://api.telegram.org/bot") + BOT_TOKEN + "/sendMessage")) return false;
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(String("{\"chat_id\":\"") + CHAT_ID + "\",\"text\":\"" + message + "\"}");
  http.end();
  return code == 200;
}

void setup() {
  Serial.begin(115200);
  if (!startCamera()) {
    Serial.println("Camera failed");
    delay(5000);
    ESP.restart();
  }
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("Ready");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED || millis() - lastCheck < CHECK_EVERY_MS) {
    delay(100);
    return;
  }
  lastCheck = millis();
  String photo = photoAsBase64();
  if (photo.length() == 0 || !fireInPhoto(photo)) return;
  Serial.println("Fire detected!");
  if (alerted && millis() - lastAlert < ALERT_GAP_MS) return;
  if (sendTelegram("Fire detected! Take action immediately.")) {
    alerted = true;
    lastAlert = millis();
  }
}

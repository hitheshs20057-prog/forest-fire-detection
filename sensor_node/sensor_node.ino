// ESP32: temperature, humidity and gas readings -> Telegram
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DHT.h>
#include "config.h"

const int DHT_PIN = 4;
const int GAS_PIN = 34;
const unsigned long REPORT_EVERY_MS = 60000;
DHT dht(DHT_PIN, DHT22);

void sendTelegram(const String &message) {
  WiFiClientSecure client;
  client.setInsecure();  // prototype only: add the server's root certificate for real use
  HTTPClient http;
  if (!http.begin(client, String("https://api.telegram.org/bot") + BOT_TOKEN + "/sendMessage")) return;
  http.addHeader("Content-Type", "application/json");
  http.POST(String("{\"chat_id\":\"") + CHAT_ID + "\",\"text\":\"" + message + "\"}");
  http.end();
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) delay(500);
}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int gas = analogRead(GAS_PIN);
  if (isnan(t) || isnan(h)) {
    Serial.println("Sensor read failed, trying again");  // never report a failed read as 0
    delay(3000);
    return;
  }
  sendTelegram("Temperature: " + String(t, 1) + " C, humidity: " + String(h, 1) +
               " %, gas (raw): " + String(gas));
  delay(REPORT_EVERY_MS);
}

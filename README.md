# Forest Fire Detection

A forest fire warning system built as a freelance project. An ESP32-CAM photographs the area, a live AI API checks each photo for fire, and an alert goes to Telegram. A second ESP32 reports temperature, humidity and gas readings to the same chat.

![Scale model with sensors, and Telegram fire alerts on a phone](forest-fire.jpg)

**[Watch the demo video](WhatsApp%20Video%202026-12-27%20at%202.32.17%20AM.mp4)**

~~~
ESP32-CAM --photo--> AI vision API --fire?--> Telegram alert
ESP32 + sensors --readings------------------> Telegram
~~~

The original prototype was demonstrated on a scale model. **The code here is a rebuilt version of that design, and it has not been tested on the hardware yet.**

## Parts

- ESP32-CAM (AI Thinker)
- ESP32 development board
- DHT22 temperature and humidity sensor on GPIO 4
- Analog gas sensor on GPIO 34 (keep its output at or below 3.3 V)

## Setup

1. Create a Telegram bot with BotFather and get your chat ID.
2. In each folder, copy `config.example.h` to `config.h` and fill in your values.
3. Install the ESP32 board package and the "DHT sensor library" by Adafruit in Arduino IDE.
4. Upload `camera_node` to the ESP32-CAM and `sensor_node` to the ESP32.

The camera checks every 15 seconds and sends at most one alert every 5 minutes.

## Limitations

- A prototype, not a certified fire alarm.
- Needs Wi-Fi and a paid or free-tier AI API that accepts images in the chat completions format.
- HTTPS certificates are not verified yet.

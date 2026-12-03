# ESP32 DHT22 MQTT Sensor

ESP32 DHT22 se temperature aur humidity readings leta hai,
Wi-Fi ke through HiveMQ public MQTT broker par publish karta hai,
aur connection tootne par reconnect karke buffered readings bhejta hai.

## Hardware and wiring

- ESP32
- DHT22
- DHT22 VCC → ESP32 3V3
- DHT22 GND → ESP32 GND
- DHT22 SDA/DATA → GPIO 15
- Built-in LED → GPIO 2

## Wokwi setup

1. Wokwi mein ESP32 project kholein.
2. `sketch.ino` aur `diagram.json` add karein.
3. Adafruit DHT sensor library aur PubSubClient library add karein.
4. Simulation start karein aur Serial Monitor dekhein.

## MQTT

- Broker: `broker.hivemq.com`
- ESP32 MQTT port: `1883`
- Topic: `wokwi/esp32/dht22`

HiveMQ WebSocket client mein messages dekhne ke liye broker ka WebSocket endpoint use karein aur isi topic ko subscribe karein.

## Offline behavior

Readings connection na hone par ESP32 ki RAM mein buffer hoti hain.
Connection wapas aane par buffer se publish hoti hain.
Simulation/device restart hone par RAM buffer clear ho jata hai.

#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

#define DHTPIN 15
#define DHTTYPE DHT22
#define LED_PIN 2

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_topic = "wokwi/esp32/dht22";

WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);

unsigned long lastRead = 0;
unsigned long lastWiFiAttempt = 0;
unsigned long lastMQTTAttempt = 0;
unsigned long lastLEDBlink = 0;

const unsigned long READ_INTERVAL = 2000;
const unsigned long RECONNECT_INTERVAL = 5000;
const unsigned long LED_INTERVAL = 500;

struct SensorData {
  float temperature;
  float humidity;
};

const int BUFFER_SIZE = 30;
SensorData dataBuffer[BUFFER_SIZE];
int head = 0;
int count = 0;
int droppedReadings = 0;

void connectWiFi() {
  Serial.println("Starting WiFi connection...");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password, 6);
  lastWiFiAttempt = millis();
}

void saveReading(float temp, float hum) {
  if (count >= BUFFER_SIZE) {
    head = (head + 1) % BUFFER_SIZE;
    count--;
    droppedReadings++;
    Serial.println("Buffer full! Oldest reading removed.");
  }

  int index = (head + count) % BUFFER_SIZE;
  dataBuffer[index] = {temp, hum};
  count++;

  Serial.print("Reading saved. Buffer: ");
  Serial.println(count);
}

void connectMQTT() {
  if (WiFi.status() != WL_CONNECTED) return;

  Serial.println("Connecting to HiveMQ public broker...");

  if (client.connect("ESP32_DHT22_Wokwi_Client")) {
    Serial.println("HiveMQ connected!");
  } else {
    Serial.print("MQTT connection failed. State: ");
    Serial.println(client.state());
  }

  lastMQTTAttempt = millis();
}

void publishBufferedReadings() {
  if (!client.connected() || count == 0) return;

  SensorData data = dataBuffer[head];
  char message[100];

  snprintf(message, sizeof(message),
           "{\"temperature\":%.1f,\"humidity\":%.1f}",
           data.temperature, data.humidity);

  if (client.publish(mqtt_topic, message)) {
    Serial.print("Published to ");
    Serial.print(mqtt_topic);
    Serial.print(": ");
    Serial.println(message);

    head = (head + 1) % BUFFER_SIZE;
    count--;
  } else {
    Serial.println("Publish failed; reading remains in buffer.");
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  dht.begin();

  client.setServer(mqtt_server, mqtt_port);
  client.setBufferSize(256);
  client.setKeepAlive(30);

  Serial.println("ESP32 DHT22 MQTT sensor starting...");
  connectWiFi();
}

void loop() {
  unsigned long now = millis();

  if (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_PIN, LOW);

    if (client.connected()) {
      client.disconnect();
    }

    if (now - lastWiFiAttempt >= RECONNECT_INTERVAL) {
      Serial.println("Wi-Fi disconnected. Reconnecting...");
      WiFi.reconnect();
      lastWiFiAttempt = now;
    }
  } else {
    static bool wifiMessageShown = false;

    if (!wifiMessageShown) {
      Serial.println("Wi-Fi connected!");
      Serial.print("IP address: ");
      Serial.println(WiFi.localIP());
      wifiMessageShown = true;
    }

    if (!client.connected()) {
      digitalWrite(LED_PIN, LOW);

      if (now - lastMQTTAttempt >= RECONNECT_INTERVAL) {
        connectMQTT();
      }
    } else {
      client.loop();
    }
  }

  if (now - lastRead >= READ_INTERVAL) {
    lastRead = now;

    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    if (!isnan(temp) && !isnan(hum)) {
      Serial.print("Temperature: ");
      Serial.print(temp);
      Serial.print(" °C | Humidity: ");
      Serial.print(hum);
      Serial.println(" %");

      saveReading(temp, hum);
    } else {
      Serial.println("DHT22 sensor read failed!");
    }
  }

  if (client.connected()) {
    publishBufferedReadings();

    if (now - lastLEDBlink >= LED_INTERVAL) {
      lastLEDBlink = now;
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    }
  } else {
    digitalWrite(LED_PIN, LOW);
  }
}

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <esp_task_wdt.h>
#include "secrets.h"

// Pin Definitions
#define DHTPIN 4
#define DHTTYPE DHT22
#define RELAY_PIN 26       // Actuator (e.g., Fan/Cooling Relay)
#define STATUS_LED 2       // Onboard LED

// Threshold & Timing Constants (Non-blocking)
#define TEMP_THRESHOLD 30.0
#define SENSOR_INTERVAL 5000     // 5 seconds
#define RECONNECT_INTERVAL 5000  // 5 seconds
#define WDT_TIMEOUT 10           // 10 seconds Watchdog Timer

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastSensorRead = 0;
unsigned long lastReconnectAttempt = 0;
bool manualOverride = false;

// Fail-Safe Function: Network disconnect hone par safe state
void enterFailSafeState() {
  digitalWrite(RELAY_PIN, LOW); // Actuator OFF in safe state
  digitalWrite(STATUS_LED, LOW);
}

// MQTT Callback for remote actuator control
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  if (String(topic) == MQTT_TOPIC_CONTROL) {
    if (message == "ON") {
      manualOverride = true;
      digitalWrite(RELAY_PIN, HIGH);
    } else if (message == "OFF") {
      manualOverride = true;
      digitalWrite(RELAY_PIN, LOW);
    } else if (message == "AUTO") {
      manualOverride = false;
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(STATUS_LED, OUTPUT);
  enterFailSafeState();

  dht.begin();

  // Initialize Watchdog Timer
  esp_task_wdt_init(WDT_TIMEOUT, true);
  esp_task_wdt_add(NULL);

  // Connect to Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  
  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 10000) {
    delay(250);
    Serial.print(".");
    esp_task_wdt_reset();
  }

  client.setServer(MQTT_BROKER, MQTT_PORT);
  client.setCallback(mqttCallback);
}

boolean reconnectMQTT() {
  if (client.connect(MQTT_CLIENT_ID)) {
    client.subscribe(MQTT_TOPIC_CONTROL);
    digitalWrite(STATUS_LED, HIGH);
    return true;
  }
  return false;
}

void loop() {
  // Feed the Watchdog Timer
  esp_task_wdt_reset();

  unsigned long currentMillis = millis();

  // Non-blocking Network & MQTT Connection Management
  if (WiFi.status() != WL_CONNECTED) {
    enterFailSafeState();
    if (currentMillis - lastReconnectAttempt >= RECONNECT_INTERVAL) {
      lastReconnectAttempt = currentMillis;
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  } else {
    if (!client.connected()) {
      digitalWrite(STATUS_LED, LOW);
      if (currentMillis - lastReconnectAttempt >= RECONNECT_INTERVAL) {
        lastReconnectAttempt = currentMillis;
        if (reconnectMQTT()) {
          lastReconnectAttempt = 0;
        }
      }
    } else {
      client.loop();
    }
  }

  // Non-blocking Sensor Read & Local Fail-Safe Control
  if (currentMillis - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = currentMillis;

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    if (isnan(temperature) || isnan(humidity)) {
      Serial.println("Sensor read failed! Entering fail-safe.");
      enterFailSafeState();
      return;
    }

    // Automatic Local Control (works even if offline)
    if (!manualOverride) {
      if (temperature > TEMP_THRESHOLD) {
        digitalWrite(RELAY_PIN, HIGH);
      } else {
        digitalWrite(RELAY_PIN, LOW);
      }
    }

    // Publish Telemetry if connected
    if (client.connected()) {
      String payload = "{\"temperature\":" + String(temperature, 1) +
                       ",\"humidity\":" + String(humidity, 1) +
                       ",\"actuator\":" + String(digitalRead(RELAY_PIN)) + "}";
      client.publish(MQTT_TOPIC_SENSOR, payload.c_str());
      Serial.println("Published: " + payload);
    }
  }
}

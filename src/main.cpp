
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <Update.h>
#include <WiFiClientSecure.h>
#include "config.h"
#define IR_PIN 4
#define DEVICE_ID "esp32_ac_001"

// const char* ssid = "YOUR_WIFI_SSID";
// const char* password = "YOUR_WIFI_PASSWORD";
// const char* mqtt_server = "YOUR_MQTT_BROKER";
// const int mqtt_port = 8883; // TLS port
// const char* mqtt_user = "mqtt_user";
// const char* mqtt_pass = "mqtt_password";

WiFiClientSecure espClient;
PubSubClient client(espClient);
IRsend irsend(IR_PIN);
Preferences preferences;

struct ACState {
  bool power;
  int temp;
  String mode;
  String fan;
};

ACState acState = {false, 24, "COOL", "AUTO"};

void connectWiFi() {
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(1000);
    Serial.print(".");
    retry++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected.");
  } else {
    Serial.println("\nWiFi connection failed, retrying...");
    delay(5000);
    connectWiFi();
  }
}

void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect(DEVICE_ID, mqtt_user, mqtt_pass)) {
      Serial.println("connected");
      client.subscribe("/device/" DEVICE_ID "/command");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      delay(5000);
    }
  }
}

void publishStatus() {
  StaticJsonDocument<256> doc;
  doc["power"] = acState.power;
  doc["temp"] = acState.temp;
  doc["mode"] = acState.mode;
  doc["fan"] = acState.fan;

  char buffer[256];
  size_t n = serializeJson(doc, buffer);
  client.publish("/device/" DEVICE_ID "/status", buffer, n);
}

void handleCommand(String command, JsonDocument& doc) {
  if (command == "POWER_ON") {
    acState.power = true;
  } else if (command == "POWER_OFF") {
    acState.power = false;
  } else if (command == "SET_TEMP") {
    acState.temp = doc["value"];
  } else if (command == "MODE") {
    acState.mode = doc["value"].as<String>();
  } else if (command == "FAN_SPEED") {
    acState.fan = doc["value"].as<String>();
  }

  preferences.putBool("power", acState.power);
  preferences.putInt("temp", acState.temp);
  preferences.putString("mode", acState.mode);
  preferences.putString("fan", acState.fan);

  publishStatus();
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, payload, length);
  if (error) return;

  String command = doc["command"];
  handleCommand(command, doc);
}

void setup() {
  Serial.begin(115200);
  irsend.begin();
  preferences.begin("ac_prefs", false);
  acState.power = preferences.getBool("power", false);
  acState.temp = preferences.getInt("temp", 24);
  acState.mode = preferences.getString("mode", "COOL");
  acState.fan = preferences.getString("fan", "AUTO");

  connectWiFi();

  espClient.setInsecure(); // For testing TLS
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(mqttCallback);

  publishStatus();
}

void loop() {
  if (!client.connected()) reconnectMQTT();
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  client.loop();
}


#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRrecv.h>
#include <IRutils.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <Update.h>
//#include <WiFiClientSecure.h>
#include <WifiClient.h>
#include "config.h"
#include "ACBrands.h"
#define IR_SEND_PIN 4
#define IR_RECV_PIN 14

// Global variable for dynamic DEVICE_ID
String DEVICE_ID;

// const char* ssid = "YOUR_WIFI_SSID";
// const char* password = "YOUR_WIFI_PASSWORD";
// const char* mqtt_server = "YOUR_MQTT_BROKER";
// const int mqtt_port = 8883; // TLS port
// const char* mqtt_user = "mqtt_user";
// const char* mqtt_pass = "mqtt_password";

WiFiClient espClient;
PubSubClient client(espClient);
IRsend irsend(IR_SEND_PIN);
IRrecv irrecv(IR_RECV_PIN);
decode_results results;
Preferences preferences;

// AC Brands handler
ACBrands acBrands;

struct ACState {
  bool power;
  int temp;
  String mode;
  String fan;
};

ACState acState = {false, 24, "COOL", "AUTO"};

void generateDeviceID() {
  String macAddress = WiFi.macAddress();
  // Remove colons from MAC address and convert to lowercase
  macAddress.replace(":", "");
  // macAddress.toLowerCase();
  // Create DEVICE_ID with MAC address
  DEVICE_ID = macAddress;
  Serial.println("Device ID: " + DEVICE_ID);
}

void publishIRCapture(decode_results& results) {
  StaticJsonDocument<512> doc;
  doc["device_id"] = DEVICE_ID;
  doc["type"] = "ir_capture";
  
  ACBrandType brand = acBrands.detectBrand(results.decode_type);
  doc["brand"] = acBrands.brandToString(brand);
  doc["protocol"] = (int)results.decode_type;
  doc["protocol_name"] = typeToString(results.decode_type);
  doc["value"] = String(results.value, HEX);
  doc["bits"] = results.bits;
  doc["raw_data"] = resultToHumanReadableBasic(&results);
  doc["timestamp"] = millis();
  doc["is_ac_protocol"] = acBrands.isACProtocol(results.decode_type);
  
  char buffer[512];
  serializeJson(doc, buffer);
  String topic = "devices/" + DEVICE_ID + "/ir_capture";
  client.publish(topic.c_str(), buffer);
  Serial.println("Published IR Capture: " + String(buffer));
}

void processIRReceive() {
  if (irrecv.decode(&results)) {
    // Detect brand and check if it's an AC protocol
    ACBrandType brand = acBrands.detectBrand(results.decode_type);
    bool isAC = acBrands.isACProtocol(results.decode_type);
    
    // Print to serial
    Serial.println("=== IR Signal Captured ===");
    Serial.println("Brand: " + acBrands.brandToString(brand));
    Serial.println("Protocol: " + typeToString(results.decode_type));
    Serial.println("Value: 0x" + String(results.value, HEX));
    Serial.println("Bits: " + String(results.bits));
    Serial.println("Is AC Protocol: " + String(isAC ? "Yes" : "No"));
    Serial.println("Raw Data: " + resultToHumanReadableBasic(&results));
    Serial.println("==========================");
    
    // Only process AC-related IR signals
    if (isAC) {
      // Create and save IR code data
      IRCodeData codeData;
      codeData.brand = brand;
      codeData.command = ACCommand::POWER_ON; // Default, should be detected
      codeData.protocol = results.decode_type;
      codeData.value = results.value;
      codeData.bits = results.bits;
      codeData.rawData = nullptr; // Would need to store raw data separately
      codeData.rawDataLength = 0;
      codeData.description = "Captured IR signal";
      
      // Save to ACBrands library
      acBrands.saveIRCode(codeData);
    }
    
    // Publish the capture event
    publishIRCapture(results);
    
    // Resume receiving
    irrecv.resume();
  }
}

void sendStoredIRCode(String brand, String command) {
  // Search for stored IR codes
  preferences.begin("ac_prefs", true); // Read-only mode
  size_t schLen = preferences.getBytesLength("ir_codes");
  
  if (schLen == 0) {
    Serial.println("No stored IR codes found");
    return;
  }
  
  // Implementation to retrieve and send specific IR code
  Serial.println("Searching for " + brand + " " + command + " code");
  preferences.end();
}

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
    if (client.connect(DEVICE_ID.c_str(), mqtt_user, mqtt_pass)) {
      Serial.println("connected");
      String commandTopic = "devices/" + DEVICE_ID + "/control";
      client.subscribe(commandTopic.c_str());
      Serial.println("Subscribed to: " + commandTopic);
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
  doc["device_id"] = DEVICE_ID;
  doc["mac_address"] = WiFi.macAddress();

  char buffer[256];
  size_t n = serializeJson(doc, buffer);
  String statusTopic = "devices/" + DEVICE_ID + "/status";
  client.publish(statusTopic.c_str(), buffer);
  Serial.println("Published status to: " + statusTopic);
}

void handleCommand(String command, JsonDocument& doc) {
  if (command == "POWER_ON") {
    acState.power = true;
  } else if (command == "POWER_OFF") {
    acState.power = false;
  } else if (command == "SET_TEMP") {
    acState.temp = doc["value"];
  } else if (command == "SET_MODE") {
    acState.mode = doc["value"].as<String>();
  } else if (command == "SET_FAN_SPEED") {
    acState.fan = doc["value"].as<String>();
  } else if (command == "LEARN_IR") {
    // Enable IR learning mode
    Serial.println("IR Learning Mode Activated");
    Serial.println("Point your AC remote at the IR receiver and press a button");
    
    // Send confirmation
    StaticJsonDocument<256> response;
    response["device_id"] = DEVICE_ID;
    response["status"] = "learning_mode_active";
    response["message"] = "Point remote at receiver and press button";
    
    char buffer[256];
    serializeJson(response, buffer);
    String responseTopic = "devices/" + DEVICE_ID + "/response";
    client.publish(responseTopic.c_str(), buffer);
    
  } else if (command == "SEND_IR") {
    // Send stored IR code
    String brand = doc["brand"].as<String>();
    String irCommand = doc["ir_command"].as<String>();
    sendStoredIRCode(brand, irCommand);
    
  } else if (command == "LIST_CODES") {
    // List all stored IR codes
    // Implementation for listing stored codes
    Serial.println("Listing stored IR codes...");
  }

  // Update AC state for standard commands
  if (command == "POWER_ON" || command == "POWER_OFF" || command == "SET_TEMP" || 
      command == "MODE" || command == "FAN_SPEED") {
    preferences.putBool("power", acState.power);
    preferences.putInt("temp", acState.temp);
    preferences.putString("mode", acState.mode);
    preferences.putString("fan", acState.fan);
    publishStatus();
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<256> doc;
  Serial.println("Message arrived:");
  Serial.println((char*)payload);
  DeserializationError error = deserializeJson(doc, payload, length);
  if (error) return;

  String command = doc["command"];
  handleCommand(command, doc);
}

void setup() {
  Serial.begin(115200);
  
  // Initialize IR sender and receiver
  irsend.begin();
  irrecv.enableIRIn(); // Start the IR receiver
  
  Serial.println("=== ESP32 AC Controller with IR Learning ===");
  Serial.println("IR Sender Pin: " + String(IR_SEND_PIN));
  Serial.println("IR Receiver Pin: " + String(IR_RECV_PIN));
  
  // Print supported AC brands
  Serial.println("Supported AC Brands:");
  for (int i = 0; i < AC_BRAND_MAP_SIZE; i++) {
    Serial.println("- " + String(AC_BRAND_MAP[i].name));
  }
  Serial.println("============================================");

  // //nvs_flash_erase(); // Erase the NVS partition (including credentials)
  // delay(1000);
  // ESP.restart();
  // Initialize WiFi to get MAC address
  WiFi.mode(WIFI_STA);
  Serial.println("MAC Address: " + WiFi.macAddress());
  
  // Generate unique device ID based on MAC address
  generateDeviceID();
  
  preferences.begin("ac_prefs", false);
  acState.power = preferences.getBool("power", false);
  acState.temp = preferences.getInt("temp", 24);
  acState.mode = preferences.getString("mode", "COOL");
  acState.fan = preferences.getString("fan", "AUTO");

  connectWiFi();
  
  //espClient.setInsecure(); // For testing TLS
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(mqttCallback);

  publishStatus();
  
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!client.connected()) reconnectMQTT();
  
  client.loop();
  
  // Process IR signals
  //processIRReceive();
  
  // Publish status every 30 seconds
  static unsigned long lastStatusUpdate = 0;
  if (millis() - lastStatusUpdate > 30000) {
    publishStatus();
    lastStatusUpdate = millis();
  }
  
  delay(50); // Smaller delay for better IR reception
}

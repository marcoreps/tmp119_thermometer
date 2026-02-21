#include <Wire.h>
#include "SparkFun_TMP119.h"
#include <WiFi.h>
#include <PubSubClient.h>

#define SDA_PIN 6  // Labeled D4
#define SCL_PIN 7  // Labeled D5
#define PULLUP_PIN 21 // Labeled D6
#define ALARM_PIN 2 // Labeled D0
#define TMP117_I2C_ADDRESS 0x48 // Default I2C address

const char* ssid = "aaaaaaaaaaaaaaaaaaaaa";
const char* password = "bbbbbbbbbbbbbbbbbbbbb";

const char* server = "192.168.0.28";
const char* clientName = "ESP32C3-TMP119";

unsigned long lastTriggerTime = 0;
bool isConverting = false;

TMP117 sensor;
WiFiClient wifiClient;
PubSubClient client(wifiClient);

void reconnect(){
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect(clientName)) 
      Serial.println("connected");
    else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}


void mqttEmit(String topic, String value){
  bool success = client.publish((char*) topic.c_str(), (char*) value.c_str());
  if (success) {
        Serial.print("MQTT Send Success: ");
    } else {
        Serial.print("MQTT Send FAILED: ");
    }
    Serial.print("Topic: ");
    Serial.print(topic);
    Serial.print(" Value: ");
    Serial.println(value);
}


void setup()
{
  Serial.begin(115200);
  delay(1000);

  pinMode(PULLUP_PIN, OUTPUT);
  digitalWrite(PULLUP_PIN, HIGH);
  pinMode(ALARM_PIN, INPUT_PULLUP);

  Wire.begin();
  Wire.setClock(400000);

  WiFi.begin(ssid, password);
  Serial.println("TMP119 Thermometer");
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  client.setServer(server, 1883); 

  if (sensor.begin() == true)
    Serial.println("Sensor IC found.");
  else
  {
    Serial.println("Device failed to setup- Freezing code.");
    while (1);
  }

  Serial.println("Setting 64x averaging mode.");
  sensor.setConversionAverageMode(3);
  if (sensor.getConversionAverageMode() == 3)
    Serial.println("64x averaging mode successfully configured.");
  else
    Serial.println("Error setting new averaging mode.");
}

void loop()
{
  if (!client.connected())
    reconnect();
  client.loop(); 

  unsigned long now = millis();
  if (now - lastTriggerTime >= 10000) {
    Serial.println("Triggering One-Shot Measurement...");
    sensor.setOneShotMode(); 
    lastTriggerTime = now;
    isConverting = true;
  }

  if (isConverting && (now - lastTriggerTime > 1000)) {
    if (sensor.dataReady() == true)
    {
      String influx_line = "temperature,sensor=TMP119,target_bucket=lab_sensors value=";
      float tempC = sensor.readTempC();
      influx_line += String(tempC, 4);
      mqttEmit("lab_sensors/TMP119", influx_line);
      Serial.print("Published temperature in Celsius: ");
      Serial.println(tempC,4);
      isConverting = false;
    }
  }
}
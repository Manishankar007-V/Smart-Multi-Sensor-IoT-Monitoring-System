
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// WiFi configuration
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// ThingSpeak MQTT configuration
const char* mqtt_server = "mqtt3.thingspeak.com";
const int mqtt_port = 1883;

const char* mqtt_client_id = "Fh4HHRIZGisZMDQ3ERYVKzE";
const char* mqtt_username = "Fh4HHRIZGisZMDQ3ERYVKzE";
const char* mqtt_password = "5txgzYL/T5p4u85cEB65u8H2";

const char* channel_id = "3625079";

// Sensor pins
#define MQ2_PIN 34
#define DHT_PIN 15
#define DHT_TYPE DHT22

// Output pins
#define GREEN_LED 25
#define YELLOW_LED 26
#define RED_LED 27
#define BUZZER 33

WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHT_PIN, DHT_TYPE);

unsigned long lastPublish = 0;
const unsigned long publishInterval = 20000;

// Risk thresholds: demonstration values only
const int GAS_WARNING = 1200;
const int GAS_CRITICAL = 2500;

const float TEMP_WARNING = 35.0;
const float TEMP_CRITICAL = 45.0;

String riskStatus = "NORMAL";

void connectWiFi() {
  Serial.print("Connecting to WiFi");

  WiFi.begin(ssid, password, 6);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");
}

void connectMQTT() {
  while (!client.connected()) {
    Serial.println("Connecting to MQTT...");

    if (client.connect(
      mqtt_client_id,
      mqtt_username,
      mqtt_password
    )) {
      Serial.println("MQTT Connected!");
    } else {
      Serial.print("MQTT failed, state: ");
      Serial.println(client.state());
      delay(3000);
    }
  }
}

void setAlert(String status) {
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER, LOW);

  if (status == "NORMAL") {
    digitalWrite(GREEN_LED, HIGH);
  }
  else if (status == "WARNING") {
    digitalWrite(YELLOW_LED, HIGH);
  }
  else {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(BUZZER, HIGH);
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(MQ2_PIN, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  dht.begin();

  connectWiFi();

  client.setServer(mqtt_server, mqtt_port);

  connectMQTT();
}

void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!client.connected()) {
    connectMQTT();
  }

  client.loop();

  // Read sensors
  int gasValue = analogRead(MQ2_PIN);

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT sensor reading failed!");
    delay(2000);
    return;
  }

  // Risk calculation
  bool critical =
    gasValue >= GAS_CRITICAL ||
    temperature >= TEMP_CRITICAL;

  bool warning =
    gasValue >= GAS_WARNING ||
    temperature >= TEMP_WARNING;

  if (critical) {
    riskStatus = "CRITICAL";
  }
  else if (warning) {
    riskStatus = "WARNING";
  }
  else {
    riskStatus = "NORMAL";
  }

  setAlert(riskStatus);

  // Serial monitor
  Serial.println("--------------------");
  Serial.print("Gas ADC: ");
  Serial.println(gasValue);

  Serial.print("Temperature: ");
  Serial.println(temperature);

  Serial.print("Humidity: ");
  Serial.println(humidity);

  Serial.print("Risk: ");
  Serial.println(riskStatus);

  // Publish every 20 seconds
  if (millis() - lastPublish >= publishInterval) {

    String topic = "channels/" + String(channel_id) + "/publish";

    String payload =
      "field1=" + String(gasValue) +
      "&field2=" + String(temperature, 2) +
      "&field3=" + String(humidity, 2) +
      "&field4=" + String(
        riskStatus == "NORMAL" ? 0 :
        riskStatus == "WARNING" ? 1 : 2
      );

    if (client.publish(topic.c_str(), payload.c_str())) {
      Serial.println("ThingSpeak MQTT Publish Success!");
    } else {
      Serial.println("Publish Failed!");
    }

    lastPublish = millis();
  }

  delay(2000);
}


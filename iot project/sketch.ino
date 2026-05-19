#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <PubSubClient.h>

Adafruit_MPU6050 mpu;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.hivemq.com";
const char* topic = "iot/vibration";

const int relayPin = 23;
const int ledPin = 2;
float threshold = 15.0;

WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" Connected!");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting MQTT...");
    if (client.connect("ESP32_MPU6050")) {
      Serial.println("connected");
    } else {
      Serial.print("failed rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(relayPin, OUTPUT);
  pinMode(ledPin, OUTPUT);

  Wire.begin(21, 22);

  if (!mpu.begin()) {
    Serial.println("MPU6050 not found");
    while (1);
  }

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();

  setup_wifi();
  client.setServer(mqtt_server, 1883);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float magnitude = sqrt(
    a.acceleration.x * a.acceleration.x +
    a.acceleration.y * a.acceleration.y +
    a.acceleration.z * a.acceleration.z
  );

  String statusText = "ON";

  if (magnitude > threshold) {
    statusText = "ALERT System off";
    digitalWrite(relayPin, LOW);
    digitalWrite(ledPin, LOW);   // ALERT → LED ดับ
  } else {
    digitalWrite(relayPin, HIGH);
    digitalWrite(ledPin, HIGH);  // ปกติ → LED ติด
  }

  // ส่ง MQTT
  String payload = "{\"status\":\"" + statusText + "\",\"count\":" + String(magnitude, 2) + "}";
  client.publish(topic, payload.c_str());

  Serial.print("Vibration: ");
  Serial.print(magnitude);
  Serial.print(" Status: ");
  Serial.println(statusText);

  // แสดงบน OLED
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Vibration Monitor");
  display.println("Status: " + statusText);
  display.print("Value: ");
  display.println(magnitude);
  display.display();

  delay(500);
}
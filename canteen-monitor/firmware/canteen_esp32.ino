/*
 * Canteen Seat Monitor - ESP32 + HC-SR04
 * วัดระยะทางเพื่อตรวจสอบว่าโต๊ะมีคนนั่งหรือว่าง
 * ส่งค่าผ่าน MQTT (HiveMQ public broker) ไปยัง Node-RED dashboard
 *
 * Library ที่ต้องติดตั้ง: PubSubClient (by Nick O'Leary)
 */

#include <WiFi.h>
#include <PubSubClient.h>

// ---------- ตั้งค่า WiFi (แก้เป็นของคุณ) ----------
const char* ssid = "ชื่อ_WiFi_ของคุณ";
const char* password = "รหัส_WiFi_ของคุณ";

// ---------- ตั้งค่า MQTT (HiveMQ public broker) ----------
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port = 1883;

// topic ต้องตรงกับ Node-RED flow เป๊ะ ๆ
// เปลี่ยน "canteen_xenu03" เป็นชื่อเฉพาะของคุณ (กันชนกับคนอื่นบน public broker)
const char* topic_distance = "canteen_xenu03/table1/distance";
const char* topic_status   = "canteen_xenu03/table1/status";

// ---------- ขา HC-SR04 ----------
#define TRIG_PIN 5
#define ECHO_PIN 18

WiFiClient espClient;
PubSubClient client(espClient);

long lastMsg = 0;

void setup_wifi() {
  delay(10);
  Serial.print("กำลังเชื่อมต่อ WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi เชื่อมต่อแล้ว");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("กำลังเชื่อม MQTT...");
    String clientId = "ESP32Canteen-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("เชื่อมแล้ว");
      client.publish(topic_status, "online");
    } else {
      Serial.print("ล้มเหลว rc=");
      Serial.print(client.state());
      Serial.println(" ลองใหม่ใน 5 วินาที");
      delay(5000);
    }
  }
}

// อ่านระยะทางจาก HC-SR04 (หน่วย: เซนติเมตร)
float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // timeout 30ms
  if (duration == 0) return -1;

  float distance = duration * 0.0343 / 2;
  return distance;
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  long now = millis();
  if (now - lastMsg > 1000) {   // ส่งทุก 1 วินาที
    lastMsg = now;

    float distance = readDistance();
    if (distance > 0) {
      char msg[16];
      dtostrf(distance, 1, 1, msg);
      client.publish(topic_distance, msg);
      Serial.print("ระยะทาง: ");
      Serial.print(msg);
      Serial.println(" cm");
    }
  }
}

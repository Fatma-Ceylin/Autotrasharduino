#include <Wire.h>
#include <LiquidCrystal_PCF8574.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>

// Pin tanımlamaları
#define trigPin 5    
#define echoPin 18   
#define servoPin 13  

// WiFi ve MQTT bilgileri
const char* ssid = "My-Pc";
const char* password = "test.126!";
const char* mqtt_server = "192.168.1.100"; // Bilgisayar IP'si (Mosquitto broker)

// Nesne tanımları
LiquidCrystal_PCF8574 lcd(0x27);
Servo servo;
WebServer server(80);
WiFiClient espClient;
PubSubClient client(espClient);

bool isOpen = false;

// MQTT'den gelen mesajları işleme
void callback(char* topic, byte* message, unsigned int length) {
  String msg;
  for (int i = 0; i < length; i++) {
    msg += (char)message[i];
  }

  Serial.print("MQTT mesajı: ");
  Serial.println(msg);

  if (String(topic) == "trash_bin/state") {
    if (msg == "ac") {
      servo.write(90);
      isOpen = true;
      Serial.println("Kapak açıldı (MQTT)");
    } else if (msg == "kapat") {
      servo.write(0);
      isOpen = false;
      Serial.println("Kapak kapatıldı (MQTT)");
    }
  }
}

// MQTT bağlantısı (gerekirse tekrar dener)
void reconnect() {
  while (!client.connected()) {
    Serial.print("MQTT broker'a bağlanıyor...");
    if (client.connect("ESP32Client")) {
      Serial.println("bağlandı!");
      client.subscribe("trash_bin/state"); // Topic'e abone ol
    } else {
      Serial.print("Bağlantı başarısız. Hata: ");
      Serial.print(client.state());
      Serial.println(" - 5 saniye sonra tekrar denenecek...");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  
  lcd.begin(16, 2);
  lcd.setBacklight(255);
  lcd.setCursor(0, 0);
  lcd.print("Connecting...");

  // WiFi bağlantısı
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nWiFi bağlandı: ");
  Serial.println(WiFi.localIP());

  lcd.clear();
  lcd.print("WiFi OK");

  // Servo motor kurulumu
  servo.attach(servoPin);
  servo.write(0); // Başlangıçta kapalı
  isOpen = false;

  // MQTT ayarları
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);

  // HTTP endpoint'leri
 server.on("/open", HTTP_GET, []() {
  servo.write(90);
  isOpen = true;
  if (client.connected()) {
    client.publish("trash_bin/state", "ac");
  }
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/plain", "Servo Opened");
  Serial.println("HTTP: Kapak açıldı");
});


 server.on("/close", HTTP_GET, []() {
  servo.write(0);
  isOpen = false;
  if (client.connected()) {
    client.publish("trash_bin/state", "kapat");
  }
  server.sendHeader("Access-Control-Allow-Origin", "*"); 
  server.send(200, "text/plain", "Servo Closed");
  Serial.println("HTTP: Kapak kapatıldı");
});


  server.on("/status", HTTP_GET, []() {
  String state = isOpen ? "open" : "closed";
  server.sendHeader("Access-Control-Allow-Origin", "*"); 
  server.send(200, "application/json", "{\"status\": \"" + state + "\"}");
});


  server.begin();
}

void loop() {
  server.handleClient();

  if (!client.connected()) {
    reconnect();
  }
  client.loop();
}


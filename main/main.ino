#include <WiFi.h>
#include <WebServer.h>
#include <HX711_ADC.h>
#include <LiquidCrystal_I2C.h>
#include <PubSubClient.h>
#include "config.h"

// ## MQTT CONFIG ##
const char* mqtt_server = "10.31.187.219";
const int mqtt_port = 1884;

// LWT (Last Will & Testament)
const char* LWT_TOPIC = "esp32/status";
const char* LWT_OFFLINE = "0"; // Offline message
const char* LWT_ONLINE  = "1"; // Online message

// ## LCD ICONS ##
byte icon_wifi[8]     = {B00000,B01110,B10001,B00100,B01010,B00000,B00100,B00000};
byte icon_cloud[8]    = {B00000,B00110,B01111,B11111,B11111,B00000,B00000,B00000}; 
byte icon_check[8]    = {B00000,B00001,B00011,B10110,B11100,B01000,B00000,B00000};
byte icon_cross[8]    = {B00000,B10001,B01010,B00100,B01010,B10001,B00000,B00000};
byte icon_weight[8]   = {B00100,B01110,B10001,B10001,B11111,B00100,B01110,B11111};
byte spin_frames[4][8]= {
  {B00000,B00100,B00100,B00100,B00100,B00100,B00100,B00000}, 
  {B00000,B00000,B10001,B01010,B00100,B01010,B10001,B00000}, 
  {B00000,B00000,B00000,B11111,B00000,B00000,B00000,B00000}, 
  {B00000,B10001,B01010,B00100,B01010,B10001,B00000,B00000}  
};

// ## SETTINGS ##
const int LCD_COLS = 16;
const int LCD_ROWS = 2;
const int LCD_ADDRESS = 0x27;
const float STABILITY_THRESHOLD = 1.0;
const int STABILITY_CHECKS = 5;
const int LCD_UPDATE_INTERVAL = 500;


HX711_ADC LoadCell(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
WebServer server(80);
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastLcdUpdateTime = 0;

void drawHeader() {
  lcd.setCursor(14, 0);
  lcd.write(0); // WiFi
  lcd.setCursor(15, 0);
  if (client.connected()) lcd.write(1); // Cloud
  else lcd.print(" ");
}

void callback(char* topic, byte* payload, unsigned int length) {
  // Callback placeholder
}

void reconnect() {
  while (!client.connected()) {
    String clientId = "ESP32Client-" + String(WiFi.macAddress());
    
    // Connect dengan LWT (Topic, QoS, Retain, Message)
    if (client.connect(clientId.c_str(), NULL, NULL, LWT_TOPIC, 1, true, LWT_OFFLINE)) {
      client.publish(LWT_TOPIC, LWT_ONLINE, true);
    } else {
      delay(5000);
    }
  }
}

float getStableWeight() {
  float lastWeight = 0;
  float currentWeight = 0;
  int stableCount = 0;
  int spinIdx = 0;

  LoadCell.update();
  currentWeight = LoadCell.getData() / FAKTOR_KALIBRASI;
  if (abs(currentWeight) < 0.5) currentWeight = 0.0;
  lastWeight = currentWeight;

  unsigned long delayStart = millis();
  while(millis() - delayStart < 2000) {
     client.loop(); 
     if (millis() % 200 == 0) {
       lcd.setCursor(15, 1);
       lcd.write(spinIdx + 4); 
       spinIdx = (spinIdx + 1) % 4;
     }
  }
  delay(5000);
  while (stableCount < STABILITY_CHECKS) {
    client.loop(); 
    LoadCell.update();
    currentWeight = LoadCell.getData() / FAKTOR_KALIBRASI;
    if (abs(currentWeight) < 0.5) currentWeight = 0.0;

    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 150) {
        lcd.setCursor(0, 1);
        lcd.print(String(currentWeight, 1) + " g   ");
        lcd.setCursor(15, 1);
        lcd.write(spinIdx + 4); 
        spinIdx = (spinIdx + 1) % 4;
        lastPrint = millis();
    }

    if (abs(currentWeight - lastWeight) < STABILITY_THRESHOLD) stableCount++;
    else stableCount = 0;

    lastWeight = currentWeight;
    delay(200);
  }
  return currentWeight;
}

void handleGetWeight() {
  lcd.clear();
  drawHeader();
  lcd.setCursor(0, 0); lcd.print("Menganalisis..");
  
  float weight = getStableWeight();

  lcd.clear();
  drawHeader();
  
  if (weight > 0) {
    server.send(200, "text/plain", String(weight, 1));
    lcd.setCursor(0, 0); lcd.print("SELESAI "); lcd.write(2); // Centang
    lcd.setCursor(0, 1); lcd.write(3); // Ikon Berat
    lcd.print(" " + String(weight, 1) + " g");
  } else {
    server.send(400, "text/plain", "Berat tidak terdeteksi atau nol.");
    lcd.setCursor(0, 0); lcd.print("GAGAL "); lcd.write(3); // Silang
    lcd.setCursor(0, 1); lcd.print("Berat Nol!");
  }
  
  unsigned long finishTime = millis();
  while(millis() - finishTime < 3000) {
    client.loop(); delay(50);
  }
  lcd.clear();
}

void handleTest() {
  server.send(200, "text/plain", "ESP32 OK");
}

void setup() {
  Serial.begin(115200);
  
  // Init LCD & Icons
  lcd.init(); lcd.backlight();
  lcd.createChar(0, icon_wifi);
  lcd.createChar(1, icon_cloud);
  lcd.createChar(2, icon_check);
  lcd.createChar(3, icon_cross); 
  lcd.createChar(4, spin_frames[0]);
  lcd.createChar(5, spin_frames[1]);
  lcd.createChar(6, spin_frames[2]);
  lcd.createChar(7, spin_frames[3]);
  lcd.createChar(3, icon_weight); 

  lcd.setCursor(3, 0); lcd.print("NutriTrack");
  lcd.setCursor(0, 1); lcd.print("Pantau Kalorimu ");
  delay(2000);

  // Init Sensor
  LoadCell.begin(); LoadCell.start(2000, true);
  if (LoadCell.getTareTimeoutFlag()) {
    lcd.clear(); lcd.print("Error Timbangan"); while(1);
  }

  // Init WiFi
  lcd.clear(); lcd.print("Koneksi WiFi");
  WiFi.config(staticIP, gateway, subnet);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int progress = 0;
  while (WiFi.status() != WL_CONNECTED) {
    lcd.setCursor(progress, 1); lcd.write(255); 
    delay(300);
    progress++;
    if(progress > 15) progress = 0;
  }
  
  // Init MQTT & Server
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  
  server.on("/getWeight", HTTP_GET, handleGetWeight);
  server.on("/test", HTTP_GET, handleTest);
  server.begin();

  lcd.clear();
  lcd.setCursor(1, 0); lcd.print("Terhubung Wifi");
  lcd.setCursor(1, 1); lcd.print(WiFi.localIP());
  delay(2000);
  lcd.clear();
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop(); 
  server.handleClient();

  if (millis() - lastLcdUpdateTime > LCD_UPDATE_INTERVAL) {
    lastLcdUpdateTime = millis();
    LoadCell.update();
    float weight = LoadCell.getData() / FAKTOR_KALIBRASI;
    if (abs(weight) < 0.5) weight = 0.0;


    drawHeader(); 
    
    lcd.setCursor(0, 1); 
    lcd.write(3); 
    lcd.print(" " + String(weight, 1) + " g      ");
  }
}

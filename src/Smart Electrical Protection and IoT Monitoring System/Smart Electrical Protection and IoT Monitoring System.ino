// ============================================================
//   Smart Electrical Protection & Monitoring System
// ============================================================

//   Blynk:
//     V0 = Temperature
//     V1 = Humidity
//     V2 = Current (B1K raw)
//     V3 = Fault Status
//     V4 = Relay Control
//     V5 = Voltage


#define BLYNK_TEMPLATE_ID   "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smart Electronic Monitoring and Protection System"
#define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ArduinoJson.h>
#include <BlynkSimpleEsp32.h>

//   WiFi & Telegram

const char* ssid     = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";
const char* botToken = "YOUR_TELEGRAM_BOT_TOKEN";
const char* chatID   = "YOUR_TELEGRAM_CHAT_ID";

//   Pin Definitions

#define DHTPIN      32
#define DHTTYPE     DHT11
#define CURRENT_PIN 33
#define VOLTAGE_PIN 34
#define RELAY_PIN   26
#define LED_PIN     27
#define BUZZER_PIN  25


//   Thresholds

#define TEMP_MAX       38.0
#define HUMIDITY_MAX   50.0
#define CURRENT_FAULT  3500
#define CURRENT_CLEAR  2800
#define VOLTAGE_MAX    15.0
#define VOLTAGE_MIN     8.0


//   Objects

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);
BlynkTimer timer;


//   Global Variables

float  temperature  = 0;
float  humidity     = 0;
int    currentRaw   = 0;
float  voltage      = 0.0;
bool   relayTripped = false;
bool   systemFault  = false;
String faultReason  = "";
bool   alertSent    = false;

unsigned long faultStartTime = 0;
unsigned long clearStartTime = 0;
#define FAULT_DELAY  1000UL
#define CLEAR_DELAY  2000UL

long          lastUpdateID      = 0;
unsigned long lastTelegramCheck = 0;
#define TELEGRAM_INTERVAL 3000UL

//   Forward Declaration

void sendTelegram(String message);


//   Blynk — Relay Control (V4)

BLYNK_WRITE(V4) {
  int val = param.asInt();
  if (!systemFault) {
    if (val == 1) {
      digitalWrite(RELAY_PIN, LOW);
      digitalWrite(LED_PIN, HIGH);
      relayTripped = false;
      sendTelegram("Relay ON - Load Connected from Blynk");
    } else {
      digitalWrite(RELAY_PIN, HIGH);
      digitalWrite(LED_PIN, LOW);
      relayTripped = true;
      sendTelegram("Relay OFF - Load Disconnected from Blynk");
    }
  } else {
    Blynk.virtualWrite(V4, 0);
    sendTelegram("Cannot control - Fault active: " + faultReason);
  }
}

//   Send Data to Blynk

void sendToBlynk() {
  Blynk.virtualWrite(V0, temperature);
  Blynk.virtualWrite(V1, humidity);
  Blynk.virtualWrite(V2, currentRaw);
  Blynk.virtualWrite(V3, systemFault ? faultReason : "NORMAL");
  Blynk.virtualWrite(V5, voltage);
}

//   Send Telegram Message

void sendTelegram(String message) {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = "https://api.telegram.org/bot";
  url += botToken;
  url += "/sendMessage?chat_id=";
  url += chatID;
  url += "&text=";
  message.replace(" ", "%20");
  message.replace("\n", "%0A");
  message.replace("!", "%21");
  message.replace(":", "%3A");
  url += message;
  http.begin(client, url);
  int code = http.GET();
  Serial.println("[Telegram] HTTP: " + String(code));
  http.end();
}

//   Check Telegram Commands

void checkTelegramCommands() {
  if (millis() - lastTelegramCheck < TELEGRAM_INTERVAL) return;
  lastTelegramCheck = millis();
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;

  String url = "https://api.telegram.org/bot";
  url += botToken;
  url += "/getUpdates?offset=";
  url += (lastUpdateID + 1);
  url += "&limit=5&timeout=0";

  http.begin(client, url);
  int httpCode = http.GET();

  if (httpCode == 200) {
    String payload = http.getString();
    DynamicJsonDocument doc(4096);
    DeserializationError err = deserializeJson(doc, payload);
    if (err) { http.end(); return; }

    JsonArray results = doc["result"].as<JsonArray>();
    for (JsonObject update : results) {
      lastUpdateID = update["update_id"].as<long>();
      String text = "";
      if (update["message"]["text"].is<String>()) {
        text = update["message"]["text"].as<String>();
      }
      text.toLowerCase(); text.trim();

      if (text == "/status") {
        String msg = "SYSTEM STATUS\n";
        msg += "Temp: " + String(temperature, 1) + "C\n";
        msg += "Humidity: " + String(humidity, 1) + "%\n";
        msg += "Voltage: " + String(voltage, 1) + "V\n";
        msg += "Current Raw: " + String(currentRaw) + "\n";
        msg += "Relay: " + String(relayTripped ? "TRIPPED" : "NORMAL") + "\n";
        msg += "Fault: " + String(systemFault ? faultReason : "NONE");
        sendTelegram(msg);

      } else if (text == "/temp") {
        sendTelegram("Temp: " + String(temperature,1) + "C\nHumidity: " + String(humidity,1) + "%");

      } else if (text == "/voltage") {
        sendTelegram("Voltage: " + String(voltage,1) + "V");

      } else if (text == "/current") {
        sendTelegram("Current Raw: " + String(currentRaw) + "\nRelay: " + String(relayTripped?"TRIPPED":"NORMAL"));

      } else if (text == "/relay on") {
        if (!systemFault) {
          digitalWrite(RELAY_PIN, LOW);
          digitalWrite(LED_PIN, HIGH);
          relayTripped = false;
          Blynk.virtualWrite(V4, 1);
          sendTelegram("Relay ON - Load Connected");
        } else {
          sendTelegram("Cannot turn ON - Fault: " + faultReason);
        }

      } else if (text == "/relay off") {
        digitalWrite(RELAY_PIN, HIGH);
        digitalWrite(LED_PIN, LOW);
        relayTripped = true;
        Blynk.virtualWrite(V4, 0);
        sendTelegram("Relay OFF - Load Disconnected");

      } else if (text == "/help" || text == "/start") {
        String msg = "Smart Protection Bot\n\n";
        msg += "/status - Full system status\n";
        msg += "/temp - Temperature and Humidity\n";
        msg += "/voltage - Voltage reading\n";
        msg += "/current - Current reading\n";
        msg += "/relay on - Turn load ON\n";
        msg += "/relay off - Turn load OFF\n";
        msg += "/help - Show commands";
        sendTelegram(msg);

      } else if (text.length() > 0) {
        sendTelegram("Unknown command. Type /help");
      }
    }
  }
  http.end();
}

//   Buzzer

unsigned long lastBuzzerToggle = 0;
bool buzzerState      = false;
int  buzzerBeepCount  = 0;
int  buzzerBeepTarget = 0;

void triggerBuzzer(int beeps) {
  buzzerBeepCount  = 0;
  buzzerBeepTarget = beeps * 2;
  buzzerState      = false;
  lastBuzzerToggle = 0;
}

void stopBuzzer() {
  buzzerBeepCount  = buzzerBeepTarget;
  buzzerState      = false;
  digitalWrite(BUZZER_PIN, LOW);
}

void updateBuzzer() {
  if (buzzerBeepCount >= buzzerBeepTarget) {
    digitalWrite(BUZZER_PIN, LOW);
    return;
  }
  if (millis() - lastBuzzerToggle >= 300UL) {
    lastBuzzerToggle = millis();
    buzzerState = !buzzerState;
    digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
    buzzerBeepCount++;
  }
}

//   LCD

unsigned long lastLCDUpdate = 0;
bool lcdPage = false;

void updateLCD() {
  if (millis() - lastLCDUpdate < 3000UL) return;
  lastLCDUpdate = millis();
  lcdPage = !lcdPage;
  lcd.clear();
  if (!lcdPage) {
    // Screen 1 — T, H, V
    lcd.setCursor(0, 0);
    lcd.print("T:"); lcd.print(temperature, 1);
    lcd.print("C H:"); lcd.print(humidity, 0); lcd.print("%");
    lcd.setCursor(0, 1);
    lcd.print("V:"); lcd.print(voltage, 1);
    lcd.print("V "); lcd.print(relayTripped ? "TRIP!" : "SAFE ");
  } else {
    // Screen 2 — Status
    lcd.setCursor(0, 0);
    if (systemFault) lcd.print("!! FAULT !!     ");
    else             lcd.print("STATUS: NORMAL  ");
    lcd.setCursor(0, 1);
    if (systemFault) lcd.print(faultReason);
    else             lcd.print("ALL SYSTEMS OK  ");
  }
}

//   Read Sensors

void readSensors() {
  // DHT11
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) temperature = t;
  if (!isnan(h)) humidity    = h;

  // B1K Current
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(CURRENT_PIN);
    delay(2);
  }
  currentRaw = sum / 10;

  // Voltage Sensor
  int rawV = analogRead(VOLTAGE_PIN);
  voltage   = (rawV / 4095.0) * 25.0;
}

//   Fault Detection

bool isRawFault(String &reason) {
  if (temperature > TEMP_MAX) {
    reason = "OVERHEATING";
    return true;
  }
  if (humidity > HUMIDITY_MAX) {
    reason = "HIGH HUMIDITY";
    return true;
  }
  if (voltage > VOLTAGE_MAX) {
    reason = "OVERVOLTAGE";
    return true;
  }
  if (voltage < VOLTAGE_MIN && voltage > 1.0) {
    reason = "UNDERVOLTAGE";
    return true;
  }
  if (!relayTripped && currentRaw > CURRENT_FAULT) {
    reason = "OVERCURRENT";
    return true;
  }
  if (relayTripped && currentRaw > CURRENT_CLEAR) {
    reason = "OVERCURRENT";
    return true;
  }
  return false;
}

//   Check Faults

void checkFaults() {
  String reason = "";
  bool rawFault = isRawFault(reason);

  if (rawFault) {
    clearStartTime = 0;
    if (faultStartTime == 0) faultStartTime = millis();
    if (!relayTripped && millis() - faultStartTime >= FAULT_DELAY) {
      systemFault  = true;
      faultReason  = reason;
      digitalWrite(RELAY_PIN, HIGH);
      digitalWrite(LED_PIN,   LOW);
      relayTripped = true;
      triggerBuzzer(3);
      Blynk.virtualWrite(V4, 0);
      Blynk.virtualWrite(V3, faultReason);
      if (!alertSent) {
        faultReason.trim();
        String msg = "FAULT ALERT\n";
        msg += "Reason: " + faultReason + "\n";
        msg += "Temp: " + String(temperature, 1) + "C\n";
        msg += "Humidity: " + String(humidity, 1) + "%\n";
        msg += "Voltage: " + String(voltage, 1) + "V\n";
        msg += "Load: DISCONNECTED";
        sendTelegram(msg);
        alertSent = true;
      }
    }
  } else {
    faultStartTime = 0;
    if (relayTripped) {
      if (clearStartTime == 0) clearStartTime = millis();
      if (millis() - clearStartTime >= CLEAR_DELAY) {
        systemFault    = false;
        faultReason    = "";
        digitalWrite(RELAY_PIN, LOW);
        digitalWrite(LED_PIN,   HIGH);
        stopBuzzer();
        relayTripped   = false;
        clearStartTime = 0;
        alertSent      = false;
        Blynk.virtualWrite(V4, 1);
        Blynk.virtualWrite(V3, "NORMAL");
        sendTelegram("System RECOVERED\nLoad RECONNECTED");
      }
    } else {
      systemFault = false;
      faultReason = "";
    }
  }
}

//   Debug

unsigned long lastDebug = 0;
void printDebug() {
  if (millis() - lastDebug < 1000UL) return;
  lastDebug = millis();
  Serial.print("T:"); Serial.print(temperature,1);
  Serial.print("C | H:"); Serial.print(humidity,1);
  Serial.print("% | V:"); Serial.print(voltage,1);
  Serial.print("V | Raw:"); Serial.print(currentRaw);
  Serial.print(" | Relay:"); Serial.print(relayTripped?"TRIP":"OK");
  Serial.print(" | Fault:"); Serial.println(systemFault?faultReason:"NONE");
}

//   SETUP

void setup() {
  Serial.begin(115200);
  Serial.println("=== Smart Protection System v12.0 ===");

  pinMode(RELAY_PIN,  OUTPUT);
  pinMode(LED_PIN,    OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(RELAY_PIN,  LOW);
  digitalWrite(LED_PIN,    HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Smart Protection");
  lcd.setCursor(0, 1); lcd.print("Connecting...   ");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("System Online!");
  lcd.setCursor(0, 1); lcd.print(WiFi.localIP().toString());
  delay(2000);

  timer.setInterval(2000L, sendToBlynk);

  sendTelegram("System ONLINE\nAll systems ready\nType /help for commands");

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("System Ready!   ");
  delay(1000);
  lcd.clear();

  digitalWrite(BUZZER_PIN, HIGH); delay(150); digitalWrite(BUZZER_PIN, LOW);
  Serial.println("=== Setup Complete ===");
}


void loop() {
  Blynk.run();
  timer.run();
  readSensors();
  checkFaults();
  updateBuzzer();
  updateLCD();
  checkTelegramCommands();
  printDebug();
}

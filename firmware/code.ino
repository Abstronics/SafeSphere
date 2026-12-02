
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ==========================================
// SAFESPHERE PIN CONFIGURATION
// ==========================================

#define MQ2_PIN       34
#define MQ135_PIN     35
#define FLAME_PIN     32

#define BUZZER_PIN    25
#define LED_PIN       26
#define BUTTON_PIN    19

#define SDA_PIN       21
#define SCL_PIN       22

// ==========================================
// TELEGRAM CONFIGURATION
// ==========================================

// Paste your NEW bot token here.
// Never upload this code with your real token
// to a public GitHub repository.

const char* BOT_TOKEN = "PASTE_YOUR_NEW_BOT_TOKEN";
const char* CHAT_ID = "8129129782";

String telegramURL;

// ==========================================
// WIFI ACCESS POINT CONFIGURATION
// ==========================================

const char* AP_SSID = "SafeSphere_Setup";
const char* AP_PASSWORD = "SafeSphere123";

WebServer server(80);
Preferences preferences;

// ==========================================
// LCD CONFIGURATION
// ==========================================

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ==========================================
// SENSOR THRESHOLDS
// ==========================================

// Provisional demonstration values.
// NOT calibrated gas safety limits.

const int MQ2_THRESHOLD = 150;
const int MQ135_THRESHOLD = 140;

// Most flame modules are active LOW.
const int FLAME_ACTIVE = LOW;

// ==========================================
// SYSTEM VARIABLES
// ==========================================

int mq2Value = 0;
int mq135Value = 0;

bool flameDetected = false;
bool gasDetected = false;
bool hazardDetected = false;

bool buzzerMuted = false;
bool previousHazard = false;
bool pendingAlert = false;

bool wifiWasConnected = false;

unsigned long lastButtonTime = 0;
unsigned long lastDisplayTime = 0;
unsigned long lastSerialTime = 0;
unsigned long lastTelegramPoll = 0;
unsigned long lastReconnectAttempt = 0;
unsigned long wifiMessageUntil = 0;

unsigned long lastAlertAttempt = 0;

const unsigned long BUTTON_DEBOUNCE = 250;
const unsigned long DISPLAY_INTERVAL = 500;
const unsigned long SERIAL_INTERVAL = 1000;
const unsigned long TELEGRAM_INTERVAL = 5000;

// ==========================================
// LCD FUNCTION
// ==========================================

void printLCDLine(int row, String message) {

  lcd.setCursor(0, row);
  lcd.print(message);

  for (int i = message.length(); i < 16; i++) {
    lcd.print(" ");
  }
}

// ==========================================
// WIFI CONFIGURATION WEBPAGE
// ==========================================

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SafeSphere Setup</title>

<style>
body {
  font-family: Arial;
  background: #101827;
  color: white;
  text-align: center;
  padding: 25px;
}

.container {
  max-width: 380px;
  margin: auto;
  background: #1e293b;
  padding: 25px;
  border-radius: 15px;
}

input {
  width: 90%;
  padding: 13px;
  margin: 10px 0;
  border: none;
  border-radius: 7px;
}

button {
  width: 100%;
  padding: 14px;
  background: #16a34a;
  color: white;
  border: none;
  border-radius: 7px;
  font-size: 16px;
  margin-top: 10px;
}

p {
  color: #cbd5e1;
}
</style>
</head>

<body>

<div class="container">

<h1>SafeSphere</h1>

<p>Wi-Fi Configuration</p>

<form action="/connect" method="POST">

<input
  type="text"
  name="ssid"
  placeholder="Wi-Fi Network Name"
  required
>

<input
  type="password"
  name="password"
  placeholder="Wi-Fi Password"
>

<button type="submit">Connect SafeSphere</button>

</form>

<p>Enter your Wi-Fi credentials to connect
your SafeSphere device to the internet.</p>

</div>

</body>
</html>
)rawliteral";

// ==========================================
// WEB SERVER ROUTES
// ==========================================

void handleRoot() {

  server.send_P(200, "text/html", webpage);

}

void handleConnect() {

  if (!server.hasArg("ssid")) {

    server.send(400, "text/plain", "Missing Wi-Fi name");
    return;

  }

  String ssid = server.arg("ssid");
  String password = server.arg("password");

  ssid.trim();

  if (ssid.length() == 0) {

    server.send(400, "text/plain", "Wi-Fi name is empty");
    return;

  }

  // Save credentials in ESP32 flash memory.

  preferences.putString("ssid", ssid);
  preferences.putString("password", password);

  server.send(
    200,
    "text/html",
    "<h2>SafeSphere</h2>"
    "<p>Credentials received!</p>"
    "<p>SafeSphere is attempting to connect to Wi-Fi.</p>"
    "<p>Check the LCD for connection status.</p>"
  );

  WiFi.disconnect(false, false);
  WiFi.begin(ssid.c_str(), password.c_str());

  lastReconnectAttempt = millis();

  Serial.println("New Wi-Fi credentials received.");

}

// ==========================================
// TELEGRAM SEND MESSAGE
// ==========================================

bool sendTelegramMessage(String message, bool addButton) {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  WiFiClientSecure client;

  // Prototype configuration.
  // Production firmware should validate the
  // Telegram server certificate.

  client.setInsecure();

  HTTPClient https;

  String url = telegramURL + "/sendMessage";

  if (!https.begin(client, url)) {
    return false;
  }

  https.setTimeout(4000);
  https.addHeader("Content-Type", "application/json");

  DynamicJsonDocument doc(2048);

  doc["chat_id"] = CHAT_ID;
  doc["text"] = message;

  if (addButton) {

    JsonObject markup = doc.createNestedObject("reply_markup");
    JsonArray keyboard = markup.createNestedArray("inline_keyboard");

    JsonArray row = keyboard.createNestedArray();

    JsonObject button = row.createNestedObject();

    button["text"] = "HOW TO DIAL 112";
    button["callback_data"] = "emergency_112";

  }

  String body;

  serializeJson(doc, body);

  int responseCode = https.POST(body);

  String response = https.getString();

  https.end();

  Serial.print("Telegram response: ");
  Serial.println(responseCode);

  return responseCode == 200;

}

// ==========================================
// TELEGRAM HAZARD ALERT
// ==========================================

void sendHazardAlert() {

  String message = "⚠️ SAFESPHERE ALERT!\n\n";
  message += "HAZARD DETECTED!\n\n";

  if (mq2Value >= MQ2_THRESHOLD) {
    message += "MQ-2: GAS ALERT\n";
  }

  if (mq135Value >= MQ135_THRESHOLD) {
    message += "MQ-135: GAS ALERT\n";
  }

  if (flameDetected) {
    message += "FLAME: DETECTED\n";
  }

  message += "\nSystem Status: DANGER";
  message += "\nImmediate attention required.";

  if (sendTelegramMessage(message, true)) {

    pendingAlert = false;

    Serial.println("Telegram hazard alert sent.");

  }
  else {

    Serial.println("Telegram alert failed.");

  }

}

// ==========================================
// TELEGRAM BUTTON CALLBACK
// ==========================================

void answerCallback(String callbackID) {

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;

  String url = telegramURL + "/answerCallbackQuery";

  if (!https.begin(client, url)) {
    return;
  }

  https.setTimeout(3000);
  https.addHeader("Content-Type", "application/json");

  DynamicJsonDocument doc(512);

  doc["callback_query_id"] = callbackID;
  doc["text"] = "Nigeria emergency number: 112";

  String body;
  serializeJson(doc, body);

  https.POST(body);
  https.end();

}

// ==========================================
// CHECK TELEGRAM BUTTON PRESSES
// ==========================================

void checkTelegramUpdates() {

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;

  String url = telegramURL + "/getUpdates?offset=" +
               String(telegramUpdateOffset) +
               "&timeout=0";

  if (!https.begin(client, url)) {
    return;
  }

  https.setTimeout(3000);

  int code = https.GET();

  if (code == 200) {

    String response = https.getString();

    DynamicJsonDocument doc(4096);

    DeserializationError error = deserializeJson(doc, response);

    if (!error && doc["ok"] == true) {

      JsonArray results = doc["result"].as<JsonArray>();

      for (JsonObject update : results) {

        long updateID = update["update_id"] | 0;

        telegramUpdateOffset = updateID + 1;

        if (update.containsKey("callback_query")) {

          String callbackID =
            update["callback_query"]["id"].as<String>();

          String callbackData =
            update["callback_query"]["data"].as<String>();

          answerCallback(callbackID);

          if (callbackData == "emergency_112") {

            sendTelegramMessage(
              "EMERGENCY NUMBER: 112\n\n"
              "Open your phone dialler and dial 112 "
              "to contact emergency services in Nigeria.\n\n"
              "The call must be placed and confirmed "
              "by you. SafeSphere cannot place the call.",
              false
            );

          }

        }

      }

    }

  }

  https.end();

}

// ==========================================
// TELEGRAM UPDATE OFFSET
// ==========================================

long telegramUpdateOffset = 0;

// ==========================================
// WIFI CONNECTION STATUS
// ==========================================

void checkWiFiStatus() {

  bool connected = (WiFi.status() == WL_CONNECTED);

  if (connected && !wifiWasConnected) {

    Serial.println("Wi-Fi Connected!");

    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    wifiMessageUntil = millis() + 2500;

  }

  if (!connected && wifiWasConnected) {

    Serial.println("Wi-Fi Disconnected!");

  }

  wifiWasConnected = connected;

  // Attempt reconnection every 15 seconds.

  if (!connected &&
      millis() - lastReconnectAttempt >= 15000) {

    String savedSSID = preferences.getString("ssid", "");

    if (savedSSID.length() > 0) {

      Serial.println("Attempting Wi-Fi reconnection...");

      WiFi.begin(
        savedSSID.c_str(),
        preferences.getString("password", "").c_str()
      );

    }

    lastReconnectAttempt = millis();

  }

}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  // SENSOR AND OUTPUT PINS

  pinMode(FLAME_PIN, INPUT);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);

  analogReadResolution(12);

  analogSetPinAttenuation(MQ2_PIN, ADC_11db);
  analogSetPinAttenuation(MQ135_PIN, ADC_11db);

  // LCD INITIALIZATION

  Wire.begin(SDA_PIN, SCL_PIN);

  lcd.init();
  lcd.backlight();

  printLCDLine(0, "   SAFESPHERE");
  printLCDLine(1, " Initializing...");

  // PREFERENCES

  preferences.begin("safesphere", false);

  // TELEGRAM

  telegramURL =
    "https://api.telegram.org/bot" + String(BOT_TOKEN);

  // WIFI AP + STATION MODE

  WiFi.mode(WIFI_AP_STA);

  WiFi.softAP(AP_SSID, AP_PASSWORD);

  Serial.println();
  Serial.println("SafeSphere Access Point Started");

  Serial.print("Setup Wi-Fi: ");
  Serial.println(AP_SSID);

  Serial.print("Setup Password: ");
  Serial.println(AP_PASSWORD);

  Serial.print("Setup webpage: http://");
  Serial.println(WiFi.softAPIP());

  // WEB SERVER

  server.on("/", HTTP_GET, handleRoot);

  server.on("/connect", HTTP_POST, handleConnect);

  server.begin();

  // LOAD PREVIOUS WIFI CREDENTIALS

  String savedSSID = preferences.getString("ssid", "");

  if (savedSSID.length() > 0) {

    String savedPassword =
      preferences.getString("password", "");

    Serial.println("Loading saved Wi-Fi credentials...");

    WiFi.begin(
      savedSSID.c_str(),
      savedPassword.c_str()
    );

  }

  delay(1000);

  printLCDLine(0, "   SAFESPHERE");
  printLCDLine(1, " SYSTEM: NORMAL");

  Serial.println("SafeSphere Ready!");

}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  unsigned long currentTime = millis();

  // HANDLE WEBPAGE REQUESTS

  server.handleClient();

  // CHECK WIFI

  checkWiFiStatus();

  // READ SENSORS

  mq2Value = analogRead(MQ2_PIN);
  mq135Value = analogRead(MQ135_PIN);

  int flameValue = digitalRead(FLAME_PIN);

  // DETECT FLAME

  flameDetected = (flameValue == FLAME_ACTIVE);

  // DETECT GAS

  bool mq2Alert = mq2Value >= MQ2_THRESHOLD;
  bool mq135Alert = mq135Value >= MQ135_THRESHOLD;

  gasDetected = mq2Alert || mq135Alert;

  // OVERALL HAZARD

  hazardDetected = gasDetected || flameDetected;

  // RESET MUTE WHEN HAZARD CLEARS

  if (!hazardDetected) {

    buzzerMuted = false;

  }

  // DETECT NEW HAZARD

  if (hazardDetected && !previousHazard) {

    pendingAlert = true;

    lastAlertAttempt = 0;

    Serial.println("NEW HAZARD DETECTED!");

  }

  if (!hazardDetected && previousHazard) {

    Serial.println("Hazard cleared.");

  }

  previousHazard = hazardDetected;

  // SILENCE BUTTON

  if (digitalRead(BUTTON_PIN) == LOW) {

    if (currentTime - lastButtonTime >= BUTTON_DEBOUNCE) {

      if (hazardDetected && !buzzerMuted) {

        buzzerMuted = true;

        Serial.println("BUZZER SILENCED");

      }

      lastButtonTime = currentTime;

    }

  }

  // LED

  digitalWrite(
    LED_PIN,
    hazardDetected ? HIGH : LOW
  );

  // BUZZER

  digitalWrite(
    BUZZER_PIN,
    (hazardDetected && !buzzerMuted) ? HIGH : LOW
  );

  // LCD DISPLAY

  if (currentTime - lastDisplayTime >= DISPLAY_INTERVAL) {

    lastDisplayTime = currentTime;

    if (hazardDetected) {

      printLCDLine(0, "  !!! HAZARD !!!");

      if (buzzerMuted) {

        printLCDLine(1, " BUZZER MUTED");

      }
      else if (flameDetected && gasDetected) {

        printLCDLine(1, " GAS + FLAME");

      }
      else if (flameDetected) {

        printLCDLine(1, " FLAME DETECTED");

      }
      else if (mq2Alert && mq135Alert) {

        printLCDLine(1, " GAS DETECTED");

      }
      else if (mq2Alert) {

        printLCDLine(1, " MQ-2 GAS ALERT");

      }
      else {

        printLCDLine(1, " MQ-135 GAS ALERT");

      }

    }

    else if (currentTime < wifiMessageUntil) {

      printLCDLine(0, "   SAFESPHERE");
      printLCDLine(1, " WIFI CONNECTED");

    }

    else {

      printLCDLine(0, "   SAFESPHERE");
      printLCDLine(1, " SYSTEM: NORMAL");

    }

  }

  // SEND PENDING TELEGRAM ALERT

  if (pendingAlert &&
      WiFi.status() == WL_CONNECTED &&
      currentTime - lastAlertAttempt >= 5000) {

    lastAlertAttempt = currentTime;

    sendHazardAlert();

  }

  // CHECK TELEGRAM BUTTON PRESSES

  if (WiFi.status() == WL_CONNECTED &&
      currentTime - lastTelegramPoll >= TELEGRAM_INTERVAL) {

    lastTelegramPoll = currentTime;

    checkTelegramUpdates();

  }

  // SERIAL MONITOR

  if (currentTime - lastSerialTime >= SERIAL_INTERVAL) {

    lastSerialTime = currentTime;

    Serial.println("--------------------------");

    Serial.print("MQ-2: ");
    Serial.println(mq2Value);

    Serial.print("MQ-135: ");
    Serial.println(mq135Value);

    Serial.print("Flame: ");
    Serial.println(flameDetected ? "DETECTED" : "NOT DETECTED");

    Serial.print("Wi-Fi: ");
    Serial.println(
      WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED"
    );

    Serial.print("System: ");
    Serial.println(hazardDetected ? "HAZARD" : "NORMAL");

    Serial.println("--------------------------");

  }

}


#define BLYNK_TEMPLATE_ID "TMPL3G-mINlC9"
#define BLYNK_TEMPLATE_NAME "Every Drop Matters  IoT Based Smart Irrigation"
#define BLYNK_AUTH_TOKEN "YWbWcFDLALBEd14Jk5eqv6LCgaTtBcv-"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "DHT.h"

const char* ssid = "realme 9 Pro 5G";
const char* password = "123456789";

// ---------- Pins ----------
#define DHTPIN 4
#define DHTTYPE DHT11
#define SOIL_PIN 34
#define RAIN_PIN 35
#define LDR_PIN 32
#define RELAY_PIN 23

// ---------- Calibration ----------
const int SOIL_DRY = 3200;    // raw reading in dry air  (0%)
const int SOIL_WET = 1400;    // raw reading in water    (100%)
const int RAIN_DRY = 4095, RAIN_WET = 1500;
const int RAIN_THRESHOLD = 20;
const int LDR_DARK = 4095, LDR_BRIGHT = 5;

// ---------- Relay ----------
const bool RELAY_ACTIVE_LOW = true;    // true: relay turns ON when the pin goes LOW

// ===== WATERING SETTINGS =====
const int LOWER_LIMIT = 50;   // pump starts when soil % is below this
const int UPPER_LIMIT = 60;   // pump stops when soil % reaches this

// ===== ALERT SETTINGS =====
const int SOIL_LOW_LIMIT = 40;     // low soil notification below this soil %
const int TEMP_HIGH = 35;          // degrees C
const int TEMP_LOW = 5;            // degrees C
const int SOIL_FAULT_RAW = 200;    // soil raw reading below this means a wiring fault

bool nLowSoil = false, nRain = false, nTemp = false, nDht = false, nSoilFault = false;
int dhtFails = 0;

// ---------- State ----------
bool relayOn = false;
bool manualOn = false;        // pump forced ON from Blynk or the web page
bool autoEnabled = true;      // Automation Control (V6), ON after every restart
bool watering = false;        // automatic watering is active
int dryCount = 0;

float temperature = NAN, humidity = NAN;
int soilRaw = 0, soilPct = 0, rainRaw = 0, rainPct = 0, ldrRaw = 0, lightPct = 0;
bool raining = false;
unsigned long lastCheck = 0;
bool serverStarted = false;

DHT dht(DHTPIN, DHTTYPE);
WiFiServer server(80);

// ---------- Helpers ----------
int readAverage(int pin) {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(pin);
    delay(5);
  }
  return sum / 10;
}

// Takes 15 readings, drops the 3 lowest and 3 highest, averages the rest
int readStable(int pin) {
  int v[15];
  for (int i = 0; i < 15; i++) { v[i] = analogRead(pin); delay(10); }
  for (int i = 0; i < 14; i++)
    for (int j = i + 1; j < 15; j++)
      if (v[j] < v[i]) { int t = v[i]; v[i] = v[j]; v[j] = t; }
  long sum = 0;
  for (int i = 3; i < 12; i++) sum += v[i];
  return sum / 9;
}

int toPercent(int raw, int fromVal, int toVal) {
  return constrain(map(raw, fromVal, toVal, 0, 100), 0, 100);
}

void setRelay(bool on) {
  if (on != relayOn) Serial.println(on ? "Relay ON" : "Relay OFF");
  relayOn = on;
  bool level = (on ^ RELAY_ACTIVE_LOW);     // active low: ON -> LOW, OFF -> HIGH
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, level ? HIGH : LOW);
}

void notify(const char* code, String msg) {
  if (Blynk.connected()) {
    Blynk.logEvent(code, msg);
    Serial.println("Notification: " + msg);
  }
}

// ---------- Pump control (runs on every loop) ----------
void controlPump() {
  // 1. Manual override from Blynk or the web page
  if (manualOn) {
    if (!relayOn) setRelay(true);
    return;
  }

  // 2. Automation switched off
  if (!autoEnabled) {
    watering = false;
    if (relayOn) setRelay(false);
    return;
  }

  // 3. Start when soil is below the lower limit (3 dry readings in a row)
  if (!watering && dryCount >= 3 && !raining) {
    watering = true;
    Serial.println("Soil below lower limit: pump ON");
    notify("watering_started", String("Watering started. Soil is ") + soilPct + "%");
  }

  // 4. Stop when soil reaches the upper limit (or it starts raining)
  if (watering && (soilPct >= UPPER_LIMIT || raining)) {
    watering = false;
    Serial.println("Pump OFF");
  }

  // 5. Relay follows the watering state
  if (relayOn != watering) setRelay(watering);
}

// ---------- Blynk ----------

// PUMP Switch (V4)
BLYNK_WRITE(V4) {
  int v = param.asInt();
  Serial.printf("Pump switch V4 received: %d\n", v);
  manualOn = (v == 1);
  watering = false;
  setRelay(manualOn);
}

// Automation Control (V6)
BLYNK_WRITE(V6) {
  autoEnabled = (param.asInt() == 1);
  Serial.printf("Automation V6 received: %d\n", autoEnabled ? 1 : 0);
  watering = false;
}

BLYNK_CONNECTED() {
  Blynk.virtualWrite(V4, relayOn ? 1 : 0);
  Blynk.virtualWrite(V6, autoEnabled ? 1 : 0);
}

void sendToBlynk() {
  if (!Blynk.connected()) return;

  if (!isnan(temperature) && !isnan(humidity)) {
    Blynk.virtualWrite(V0, temperature);
    Blynk.virtualWrite(V1, humidity);
  }
  Blynk.virtualWrite(V2, soilPct);
  Blynk.virtualWrite(V3, lightPct);
  Blynk.virtualWrite(V4, relayOn ? 1 : 0);
  Blynk.virtualWrite(V5, rainPct);

  String status;
  if (manualOn) status = "Pump ON (manual)";
  else if (watering) status = "Watering (pump ON)";
  else if (soilPct < SOIL_LOW_LIMIT) status = "Soil very low";
  else if (!autoEnabled) status = "Automation OFF";
  else if (raining) status = "Raining - pump held off";
  else if (soilPct < LOWER_LIMIT) status = "Soil is dry";
  else status = "All good";

  String values = String(isnan(temperature) ? 0 : temperature, 1) + "C   " +
                  String(isnan(humidity) ? 0 : (int)humidity) + "%   Soil " + soilPct +
                  "%   Light " + lightPct + "%   Rain " + rainPct + "%";

  Blynk.virtualWrite(V7, values + "\n" + status);
}

// Keeps Wi-Fi and Blynk connected without blocking the pump logic
void maintainConnection() {
  static unsigned long lastTry = 0;
  if (WiFi.status() == WL_CONNECTED) {
    if (Blynk.connected()) {
      Blynk.run();
    } else if (millis() - lastTry > 10000) {
      lastTry = millis();
      Blynk.connect(2000);
    }
  } else if (millis() - lastTry > 10000) {
    lastTry = millis();
    WiFi.reconnect();
  }
}

// ---------- Sensors ----------
void readSensors() {
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();

  soilRaw = readStable(SOIL_PIN);
  soilPct = toPercent(soilRaw, SOIL_DRY, SOIL_WET);
  dryCount = (soilPct < LOWER_LIMIT) ? dryCount + 1 : 0;

  rainRaw = readAverage(RAIN_PIN);
  rainPct = toPercent(rainRaw, RAIN_DRY, RAIN_WET);
  raining = rainPct > RAIN_THRESHOLD;

  ldrRaw = readAverage(LDR_PIN);
  lightPct = toPercent(ldrRaw, LDR_DARK, LDR_BRIGHT);

  Serial.printf("T:%.1f H:%.1f | Soil:%d%% (raw %d) | Rain:%d%% | Light:%d%% | Relay:%s | Manual:%s | Auto:%s\n",
                temperature, humidity, soilPct, soilRaw, rainPct, lightPct,
                relayOn ? "ON" : "OFF", manualOn ? "yes" : "no", autoEnabled ? "on" : "off");
}

// ---------- 5 kinds of push notifications ----------
// 1. watering_started  (sent from controlPump)
// 2. soil_low          soil below SOIL_LOW_LIMIT
// 3. rain_detected
// 4. temp_alert
// 5. sensor_fault      (DHT or soil sensor problem)
void checkNotifications() {
  if (!Blynk.connected()) return;

  // 2. Soil low
  if (soilPct < SOIL_LOW_LIMIT && !nLowSoil) {
    nLowSoil = true;
    notify("soil_low", String("Soil moisture is low: ") + soilPct + "%");
  }
  if (soilPct >= LOWER_LIMIT) nLowSoil = false;

  // 3. Rain
  if (raining && !nRain) {
    nRain = true;
    notify("rain_detected", String("Rain detected (") + rainPct + "%). Watering held off.");
  }
  if (!raining) nRain = false;

  // 4. Temperature out of range
  if (!isnan(temperature)) {
    if ((temperature > TEMP_HIGH || temperature < TEMP_LOW) && !nTemp) {
      nTemp = true;
      notify("temp_alert", String("Temperature out of range: ") + String(temperature, 1) + " C");
    }
    if (temperature < TEMP_HIGH - 2 && temperature > TEMP_LOW + 2) nTemp = false;
  }

  // 5. Sensor faults
  if (isnan(temperature) || isnan(humidity)) {
    if (dhtFails < 100) dhtFails++;
  } else {
    dhtFails = 0;
    nDht = false;
  }
  if (dhtFails >= 5 && !nDht) {
    nDht = true;
    notify("sensor_fault", "DHT sensor is not responding. Check wiring.");
  }

  if (soilRaw < SOIL_FAULT_RAW && !nSoilFault) {
    nSoilFault = true;
    notify("sensor_fault", "Soil sensor reads about 0. Check wiring and power.");
  }S
  if (soilRaw >= SOIL_FAULT_RAW + 100) nSoilFault = false;
}

// ---------- Local web page ----------
void handleWeb() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!serverStarted) {
    server.begin();
    serverStarted = true;
    Serial.print("Open this IP in your browser: ");
    Serial.println(WiFi.localIP());
  }

  WiFiClient client = server.available();
  if (!client) return;

  unsigned long t0 = millis();
  while (client.connected() && !client.available() && millis() - t0 < 1000) delay(1);
  String req = client.readStringUntil('\r');
  client.flush();

  bool command = true;
  if (req.indexOf("GET /on") >= 0) {
    manualOn = true;
    watering = false;
    setRelay(true);
  } else if (req.indexOf("GET /off") >= 0) {
    manualOn = false;
    watering = false;
    setRelay(false);
  } else if (req.indexOf("GET /noauto") >= 0) {
    autoEnabled = false;
    watering = false;
  } else if (req.indexOf("GET /auto") >= 0) {
    autoEnabled = true;
    watering = false;
  } else {
    command = false;
  }

  if (command) {
    if (Blynk.connected()) {
      Blynk.virtualWrite(V4, relayOn ? 1 : 0);
      Blynk.virtualWrite(V6, autoEnabled ? 1 : 0);
    }
    client.println("HTTP/1.1 303 See Other");
    client.println("Location: /");
    client.println("Connection: close");
    client.println();
    client.stop();
    return;
  }

  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html");
  client.println("Connection: close");
  client.println();

  client.println("<!DOCTYPE html><html><head>");
  client.println("<meta http-equiv='refresh' content='3'>");
  client.println("<meta name='viewport' content='width=device-width, initial-scale=1'>");
  client.println("<style>a{display:inline-block;padding:8px 14px;margin:4px;border:1px solid #444;border-radius:6px;text-decoration:none;color:#000}</style>");
  client.println("</head><body>");
  client.println("<h1>ESP32 Sensor Monitor</h1>");

  if (isnan(humidity) || isnan(temperature)) {
    client.println("<p>Failed to read from DHT sensor! Check wiring.</p>");
  } else {
    client.print("<p><b>Temperature:</b> ");
    client.print(temperature);
    client.println(" &deg;C</p>");
    client.print("<p><b>Humidity:</b> ");
    client.print(humidity);
    client.println(" %</p>");
  }

  client.print("<p><b>Soil Moisture:</b> ");
  client.print(soilPct);
  client.print(" % (raw: ");
  client.print(soilRaw);
  client.println(")</p>");

  client.print("<p><b>Rain:</b> ");
  client.print(raining ? "Raining" : "No rain");
  client.print(" (");
  client.print(rainPct);
  client.println(" %)</p>");

  client.print("<p><b>Light:</b> ");
  client.print(lightPct);
  client.println(" %</p>");

  client.print("<h2>Relay: ");
  client.print(relayOn ? "ON" : "OFF");
  client.println("</h2>");

  client.print("<p>Mode: <b>");
  client.print(manualOn ? "MANUAL ON" : (watering ? "AUTO (watering)" : (autoEnabled ? "AUTO" : "AUTO OFF")));
  client.println("</b></p>");

  client.println("<a href='/on'>Pump ON</a>");
  client.println("<a href='/off'>Pump OFF</a>");
  client.println("<a href='/auto'>Automation ON</a>");
  client.println("<a href='/noauto'>Automation OFF</a>");

  client.println("</body></html>");
  client.stop();
}

// ---------- Setup / Loop ----------
void setup() {
  Serial.begin(115200);

  setRelay(false);          // pump OFF at startup

  dht.begin();
  analogReadResolution(12);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to Wi-Fi");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  Blynk.config(BLYNK_AUTH_TOKEN);
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.connect(5000);
  } else {
    Serial.println("No Wi-Fi: running locally, will keep retrying");
  }

  readSensors();
  sendToBlynk();
}

void loop() {
  maintainConnection();
  controlPump();

  if (millis() - lastCheck >= 2000) {
    lastCheck = millis();
    readSensors();
    sendToBlynk();
    checkNotifications();
  }

  handleWeb();
}
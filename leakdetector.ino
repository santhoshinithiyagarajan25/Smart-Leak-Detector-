#define BLYNK_TEMPLATE_ID "TMPL30NVecnyc"
#define BLYNK_TEMPLATE_NAME "New Template"
#define BLYNK_AUTH_TOKEN "1aiLyTObxxH1UALbTwAMYRRlDt8QoZsx"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// Wi-Fi credentials
char ssid[] = "SANTHOSHINI";
char pass[] = "password";

// ESP32 connections
#define WATER_SENSOR 34
#define LED_PIN 33
#define BUZZER_PIN 32

// Change to LOW if your sensor works in reverse
#define WATER_ACTIVE HIGH

// Leak location
const char* LEAK_LOCATION = "Sensor Zone 1";

// Timing
const unsigned long DEBOUNCE_TIME = 300;
const unsigned long BLINK_INTERVAL = 300;
const unsigned long WIFI_RETRY = 10000;
const unsigned long BLYNK_RETRY = 5000;

// Timing variables
unsigned long lastSensorChange = 0;
unsigned long lastBlink = 0;
unsigned long lastWiFiRetry = 0;
unsigned long lastBlynkRetry = 0;

// Sensor variables
bool rawWaterState = false;
bool waterDetected = false;
bool firstReading = true;

// Alarm variables
bool alarmState = false;

// Notification variables
bool notificationPending = false;

// Dashboard variables
bool dashboardNeedsUpdate = true;
bool previousConnection = false;

void setup() {

  Serial.begin(115200);

  pinMode(WATER_SENSOR, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" SMART HOUSEHOLD LEAK DETECTOR");
  Serial.println("==============================");

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, pass);

  Blynk.config(BLYNK_AUTH_TOKEN);

  Serial.println("System started");
  Serial.println("Waiting for sensor...");
}

void loop() {

  // 1. WI-FI RECONNECTION
  if (WiFi.status() != WL_CONNECTED) {

    if (millis() - lastWiFiRetry >= WIFI_RETRY) {

      lastWiFiRetry = millis();

      Serial.println("Wi-Fi disconnected. Reconnecting...");
      WiFi.reconnect();
    }
  }

  // 2. BLYNK CONNECTION
  if (WiFi.status() == WL_CONNECTED) {

    if (!Blynk.connected()) {

      if (millis() - lastBlynkRetry >= BLYNK_RETRY) {

        lastBlynkRetry = millis();

        Serial.println("Connecting to Blynk...");
        Blynk.connect(500);
      }
    }

    if (Blynk.connected()) {
      Blynk.run();
    }
  }

  // 3. READ SENSOR
  bool currentRawState =
    (digitalRead(WATER_SENSOR) == WATER_ACTIVE);

  if (firstReading) {

    rawWaterState = currentRawState;
    waterDetected = currentRawState;
    lastSensorChange = millis();
    firstReading = false;

    if (waterDetected) {
      notificationPending = true;
      Serial.println("WATER DETECTED AT STARTUP!");
    }

  } else {

    // Detect raw sensor changes
    if (currentRawState != rawWaterState) {
      rawWaterState = currentRawState;
      lastSensorChange = millis();
    }

    // Accept only stable sensor readings
    if (rawWaterState != waterDetected &&
        millis() - lastSensorChange >= DEBOUNCE_TIME) {

      waterDetected = rawWaterState;

      if (waterDetected) {

        Serial.println();
        Serial.println("!!! WATER LEAKAGE DETECTED !!!");
        Serial.print("Location: ");
        Serial.println(LEAK_LOCATION);

        // Queue one notification for this new leak
        notificationPending = true;

      } else {

        Serial.println("NO WATER - SYSTEM SAFE");

        // Allow the next wet transition to create a new alert
        // Do not erase a notification that is still waiting to send
      }

      dashboardNeedsUpdate = true;
    }
  }

  // 4. LED AND BUZZER
  if (waterDetected) {

    if (millis() - lastBlink >= BLINK_INTERVAL) {

      lastBlink = millis();
      alarmState = !alarmState;

      digitalWrite(LED_PIN, alarmState);
      digitalWrite(BUZZER_PIN, alarmState);
    }

  } else {

    alarmState = false;

    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }

  // 5. CHECK BLYNK CONNECTION
  bool connectedNow = Blynk.connected();

  if (connectedNow && !previousConnection) {

    Serial.println("BLYNK ONLINE!");

    dashboardNeedsUpdate = true;
  }

  if (!connectedNow && previousConnection) {

    Serial.println("BLYNK OFFLINE!");
  }

  previousConnection = connectedNow;

  // 6. UPDATE BLYNK DASHBOARD
  if (Blynk.connected() && dashboardNeedsUpdate) {

    Blynk.virtualWrite(V0, waterDetected ? 1 : 0);

    Blynk.virtualWrite(
      V1,
      waterDetected ? LEAK_LOCATION : "No leakage"
    );

    dashboardNeedsUpdate = false;

    Serial.println("Dashboard updated");
  }

  // 7. SEND NOTIFICATION
  if (Blynk.connected() && notificationPending) {

    Serial.println("Sending leak notification...");

    Blynk.logEvent(
      "water_leak",
      "WARNING! Water leakage detected at Sensor Zone 1. Please check immediately!"
    );

    notificationPending = false;

    Serial.println("Notification event submitted to Blynk");
  }

}
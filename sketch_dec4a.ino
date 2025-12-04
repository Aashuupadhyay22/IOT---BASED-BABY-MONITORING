#include <DHT.h>

const int DHT_PIN    = 4;
const int PIR_PIN    = 2;
const int LDR_PIN    = 3;
const int LED_PIN    = 8;
const int BUZZER_PIN = 9;
const int MIC_PIN    = A0;

#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);

const unsigned long MOTION_AWAKE_THRESHOLD = 10000UL;
const unsigned long MOTION_SLEEP_TIMEOUT   = 15000UL;
const unsigned long DHT_INTERVAL_MS        = 4000UL;

// Buzzer: 4s ON → 2s OFF repeating
const unsigned long BUZZ_ON_MS  = 4000;
const unsigned long BUZZ_OFF_MS = 2000;

float lastTemp = NAN;
float lastHum  = NAN;
unsigned long lastDhtRead = 0;

bool isDark     = false;
bool motionNow  = false;
bool babyAwake  = false;
unsigned long motionStartTime = 0;
unsigned long lastMotionTime  = 0;

bool ledState    = false;
bool buzzerState = false;
unsigned long buzzerTimer = 0;
bool buzzerOnPhase = true;

unsigned long lastSend = 0;

void setup() {
  Serial.begin(9600);
  pinMode(PIR_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  dht.begin();
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
}

void loop() {
  unsigned long now = millis();

  isDark = (digitalRead(LDR_PIN) == HIGH);  
  motionNow = digitalRead(PIR_PIN);
  int micVal = analogRead(MIC_PIN);

  if (now - lastDhtRead >= DHT_INTERVAL_MS) {
    lastDhtRead = now;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) lastTemp = t;
    if (!isnan(h)) lastHum = h;
  }

  if (motionNow) {
    if (motionStartTime == 0) motionStartTime = now;
    lastMotionTime = now;

    if (!babyAwake && (now - motionStartTime >= MOTION_AWAKE_THRESHOLD)) {
      babyAwake = true;
    }
  } else {
    motionStartTime = 0;
    if (babyAwake && (now - lastMotionTime >= MOTION_SLEEP_TIMEOUT)) {
      babyAwake = false;
    }
  }

  // LED only when Awake AND Dark
  ledState = babyAwake && isDark;
  digitalWrite(LED_PIN, ledState);

  // Buzzer: 4s ON → 2s OFF cycle while awake
  if (babyAwake) {
    if (buzzerOnPhase && (now - buzzerTimer >= BUZZ_ON_MS)) {
      buzzerOnPhase = false;
      buzzerTimer = now;
    } else if (!buzzerOnPhase && (now - buzzerTimer >= BUZZ_OFF_MS)) {
      buzzerOnPhase = true;
      buzzerTimer = now;
    }
    buzzerState = buzzerOnPhase;
  } else {
    buzzerState = false;
    buzzerOnPhase = true;
  }
  digitalWrite(BUZZER_PIN, buzzerState);

  // Report buzzer ON whenever awake
  int buzStateForDisplay = babyAwake ? 1 : 0;

  // Send data every 1s
  if (now - lastSend >= 1000) {
    lastSend = now;

    Serial.print(lastTemp, 1); Serial.print(',');
    Serial.print(lastHum, 1); Serial.print(',');
    Serial.print(isDark ? 1 : 0); Serial.print(',');
    Serial.print(motionNow ? 1 : 0); Serial.print(',');
    Serial.print(micVal); Serial.print(',');
    Serial.print(ledState ? 1 : 0); Serial.print(',');
    Serial.print(buzStateForDisplay); Serial.print(',');
    Serial.println(babyAwake ? 1 : 0);
  }
}void setup() {
  // put your setup code here, to run once:

}

void loop() {
  // put your main code here, to run repeatedly:

}

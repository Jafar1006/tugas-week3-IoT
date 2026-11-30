// ==================== KONFIGURASI BLYNK ====================
// Ganti placeholder berikut dengan kredensial Blynk Anda
#define BLYNK_TEMPLATE_ID "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_BLYNK_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"
#define BLYNK_PRINT Serial

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <FirebaseESP32.h>
#include "addons/TokenHelper.h"

// ==================== KONFIGURASI WIFI ====================
// Untuk simulasi Wokwi, gunakan "Wokwi-GUEST" dengan password ""
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// ==================== KONFIGURASI FIREBASE ====================
// Ganti placeholder berikut dengan kredensial Firebase Realtime Database Anda
#define FIREBASE_API_KEY "YOUR_FIREBASE_API_KEY"
#define FIREBASE_DATABASE_URL "YOUR_FIREBASE_DATABASE_URL"
#define FIREBASE_USER_EMAIL "YOUR_FIREBASE_EMAIL"
#define FIREBASE_USER_PASSWORD "YOUR_FIREBASE_PASSWORD"

// ==================== PIN HARDWARE ====================
#define PIR_PIN 27
#define LDR_PIN 34
#define BUZZER_PIN 26

// Threshold cahaya (pada modul LDR Wokwi, nilai ADC makin kecil = makin gelap)
const int LDR_DARK_THRESHOLD = 1500;

// Objek Firebase & BlynkTimer
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
BlynkTimer timer;

bool manualOverride = false;
bool buzzerState = false;

void setBuzzer(bool active) {
  buzzerState = active;
  if (active) {
    tone(BUZZER_PIN, 1000); // Bunyi frekuensi 1000 Hz
  } else {
    noTone(BUZZER_PIN);
  }
}

// Kontrol manual buzzer dari Blynk Dashboard (Virtual Pin V4: 1 = ON, 0 = AUTO)
BLYNK_WRITE(V4) {
  int val = param.asInt();
  if (val == 1) {
    manualOverride = true;
    setBuzzer(true);
    Serial.println("Buzzer: ON (Manual via Blynk V4)");
  } else {
    manualOverride = false;
    setBuzzer(false);
    Serial.println("Buzzer: Mode Otomatis (Gerakan + Gelap)");
  }
}

void setupWiFi() {
  Serial.print("Menghubungkan ke WiFi ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("WiFi Terhubung! IP: ");
  Serial.println(WiFi.localIP());
}

void setupFirebase() {
  config.api_key = FIREBASE_API_KEY;
  config.database_url = FIREBASE_DATABASE_URL;
  auth.user.email = FIREBASE_USER_EMAIL;
  auth.user.password = FIREBASE_USER_PASSWORD;
  config.token_status_callback = tokenStatusCallback;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.print("Menghubungkan ke Firebase");
  unsigned long start = millis();
  while ((auth.token.uid == "") && (millis() - start < 15000)) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();

  if (auth.token.uid != "") {
    Serial.print("Firebase Sign-In Berhasil! UID: ");
    Serial.println(auth.token.uid.c_str());
  } else {
    Serial.println("Firebase Sign-In gagal / timeout. Periksa kredensial Firebase.");
  }
}

void sendSensorData() {
  // 1. Baca Sensor PIR Motion
  int gerakan = digitalRead(PIR_PIN);
  String statusGerakan = (gerakan == HIGH) ? "TERDETEKSI" : "AMAN";

  // 2. Baca Sensor LDR (Nilai ADC 0 - 4095)
  int nilaiLDR = analogRead(LDR_PIN);
  bool kondisiGelap = (nilaiLDR < LDR_DARK_THRESHOLD);
  String statusCahaya = kondisiGelap ? "GELAP" : "TERANG";

  // 3. Logika Otomatis Aktuator Buzzer
  if (!manualOverride) {
    if (gerakan == HIGH && kondisiGelap) {
      setBuzzer(true);
    } else {
      setBuzzer(false);
    }
  }
  String statusBuzzer = buzzerState ? "ON" : "OFF";

  // 4. Kirim Data ke Blynk
  Blynk.virtualWrite(V0, nilaiLDR);
  Blynk.virtualWrite(V1, statusGerakan);
  Blynk.virtualWrite(V2, statusCahaya);
  Blynk.virtualWrite(V3, buzzerState ? 1 : 0);

  // 5. Kirim Data ke Firebase Realtime Database
  if (Firebase.ready()) {
    FirebaseJson sensorValues;
    sensorValues.add("ldr_adc", nilaiLDR);
    sensorValues.add("kondisi_cahaya", statusCahaya);
    sensorValues.add("gerakan", statusGerakan);
    sensorValues.add("alarm_buzzer", statusBuzzer);

    FirebaseJson payload;
    payload.add("device", "ESP32-SmartHome");
    payload.add("sensor_value", sensorValues);

    if (Firebase.pushJSON(fbdo, "/smart_home_iot", payload)) {
      Serial.print("[Firebase] Berhasil kirim -> ");
      Serial.println(fbdo.dataPath());
    } else {
      Serial.print("[Firebase] Gagal kirim: ");
      Serial.println(fbdo.errorReason());
    }
  } else {
    Serial.println("[Firebase] Belum siap.");
  }

  // 6. Log ke Serial Monitor
  Serial.printf("[Sensor] LDR=%d (%s) | PIR=%s | Buzzer=%s\n",
                nilaiLDR, statusCahaya.c_str(), statusGerakan.c_str(), statusBuzzer.c_str());
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  analogReadResolution(12);

  setupWiFi();
  setupFirebase();

  Serial.println("Menghubungkan ke Blynk...");
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect();

  // Kirim data ke Firebase dan Blynk setiap 5 detik
  timer.setInterval(5000L, sendSensorData);
}

void loop() {
  Blynk.run();
  timer.run();
}

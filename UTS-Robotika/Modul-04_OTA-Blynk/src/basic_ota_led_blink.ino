/*
  OTA-Blink — Basic Over-The-Air Update ESP32
  Modul 04: Pemrograman OTA Berbasis Blynk

  Fitur:
    - Upload firmware tanpa kabel USB via WiFi (ArduinoOTA)
    - Demo blink LED GPIO 2 dengan interval yang dapat diubah via OTA
    - Password proteksi OTA: "IoTOTA"
    - mDNS hostname: "esp32-ota"

  Board: DOIT ESP32 DEVKIT V1
  Library: ArduinoOTA (built-in ESP32 core)

  Cara Penggunaan:
    1. Upload firmware ini via USB (pertama kali)
    2. Buka Serial Monitor, catat IP address ESP32
    3. Di Arduino IDE: Tools → Port → Pilih "esp32-ota at 192.168.x.x"
    4. Edit kode (misal: ubah BLINK_INTERVAL), lalu Upload lagi
    5. Firmware baru akan di-push via WiFi tanpa kabel USB
*/

#include <WiFi.h>
#include <ESPmDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

// ============================================================
// KONFIGURASI WIFI (GANTI DENGAN WIFI ANDA)
// ============================================================
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ============================================================
// KONFIGURASI OTA
// ============================================================
const char* ota_hostname = "esp32-ota";
const char* ota_password = "IoTOTA";

// ============================================================
// LED BAWAAN ESP32
// ============================================================
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

// Interval blink (ms) — ubah nilai ini lalu upload via OTA untuk demo
const unsigned long BLINK_INTERVAL = 200;

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\nBooting...");

  pinMode(LED_BUILTIN, OUTPUT);

  // --- Koneksi WiFi ---
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.waitForConnectResult() != WL_CONNECTED) {
    Serial.println("Connection Failed! Rebooting...");
    delay(5000);
    ESP.restart();
  }

  // --- Konfigurasi ArduinoOTA ---
  ArduinoOTA.setHostname(ota_hostname);
  ArduinoOTA.setPassword(ota_password);

  // Callback: saat OTA dimulai
  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH)
      type = "sketch";
    else // U_SPIFFS
      type = "filesystem";
    Serial.println("Start updating " + type);
  });

  // Callback: saat OTA selesai
  ArduinoOTA.onEnd([]() {
    Serial.println("\nEnd");
  });

  // Callback: progress upload
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
  });

  // Callback: error handling
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR) Serial.println("End Failed");
  });

  // Mulai ArduinoOTA
  ArduinoOTA.begin();

  Serial.println("Ready");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  Serial.print("Hostname: ");
  Serial.println(ota_hostname);
  Serial.println("OTA password: IoTOTA");
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  // --- Inti OTA: proses update nirkabel ---
  ArduinoOTA.handle();

  // --- Blink LED bawaan (GPIO 2) ---
  static unsigned long last_toggle = 0;
  static bool led_state = false;

  if (millis() - last_toggle >= BLINK_INTERVAL) {
    last_toggle = millis();
    led_state = !led_state;
    digitalWrite(LED_BUILTIN, led_state);
  }
}

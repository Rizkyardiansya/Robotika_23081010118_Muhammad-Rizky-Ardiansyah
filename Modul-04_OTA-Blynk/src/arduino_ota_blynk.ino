/*
  iMCLab + ESP32 + OTA via Blynk.Air (Blynk.Edgent)
  Modul 04: Pemrograman OTA Berbasis Blynk

  Fitur:
    - Blynk.Inject : provisioning WiFi lewat aplikasi Blynk (sekali saja)
    - Blynk.Air    : update firmware via WiFi dari Blynk.Console
    - Kontrol motor DC (L298N) + baca RPM encoder
    - LED indikator status

  Versi Firmware: 0.1.0 (naikkan tiap OTA)

  Template Blynk: TMPL60XTXooZG — "Quickstart Template"
  Auth Token: d1BjZc6kuTzzlsrNB5nUSYvYwGSH_DOP

  Pin Mapping (iMCLab):
    GPIO 27 -> L298N IN1 (arah maju)
    GPIO 26 -> L298N IN2 (arah mundur)
    GPIO 12 -> L298N Enable A (PWM)
    GPIO 13 -> Encoder (interrupt)
    GPIO 2  -> LED indikator status

  Board: ESP32 Dev Module (Minimal SPIFFS partition)
  Library: Blynk v1.3.2 (BlynkEdgent.h)
*/

// ============================================================
// 1. IDENTITAS BLYNK TEMPLATE
// ============================================================
#define BLYNK_TEMPLATE_ID     "TMPL60XTXooZG"
#define BLYNK_TEMPLATE_NAME   "Quickstart Template"

// ============================================================
// 2. VERSI FIRMWARE — NAIKKAN SETIAP OTA
// ============================================================
#define BLYNK_FIRMWARE_VERSION  "0.1.0"

// ============================================================
// 3. DEBUG & BOARD SELECTION
// ============================================================
#define BLYNK_PRINT Serial
//#define BLYNK_DEBUG
#define APP_DEBUG
#define USE_ESP32_DEV_MODULE

#include "BlynkEdgent.h"

// ============================================================
// PIN MOTOR & ENCODER (Kit iMCLab)
// ============================================================
const int motor1Pin1 = 27;      // L298N IN1
const int motor1Pin2 = 26;      // L298N IN2
const int enable1Pin = 12;      // L298N Enable A (PWM)
const byte pin_rpm   = 13;      // Encoder sensor

// PWM motor: channel 8 (low-speed), agar tidak bentrok dengan LED indikator Edgent
// LED indikator Edgent memakai BOARD_LEDC_CHANNEL_1 = 1
const int freq       = 30000;
const int pwmChannel = 8;
const int resolution = 8;       // 8-bit (0..255)

// ============================================================
// VARIABEL RPM
// ============================================================
volatile unsigned long rev = 0;
unsigned long last_rev_count = 0;
unsigned long last_rpm_time  = 0;
float rpm = 0;

// ============================================================
// INTERRUPT ENCODER
// ============================================================
void IRAM_ATTR isr_encoder() {
  rev++;
}

// ============================================================
// BLYNK TIMER
// ============================================================
BlynkTimer motorTimer;

// ============================================================
// BACA RPM (setiap 1 detik)
// ============================================================
void readRPM() {
  unsigned long current_time = millis();
  unsigned long time_elapsed = current_time - last_rpm_time;

  if (time_elapsed >= 1000) {
    noInterrupts();
    unsigned long current_rev = rev;
    interrupts();

    int holes = 2;  // piringan encoder: 2 lubang
    float rotations = (float)(current_rev - last_rev_count) / holes;
    rpm = rotations / (time_elapsed / 60000.0);

    last_rev_count = current_rev;
    last_rpm_time  = current_time;

    // Kirim RPM ke Blynk V1
    Blynk.virtualWrite(V1, rpm);
  }
}

// ============================================================
// BLYNK HANDLERS
// ============================================================

// V0: Slider kecepatan motor (0-100%)
BLYNK_WRITE(V0) {
  int speed = param.asInt();              // 0 - 100 (%)
  speed = constrain(speed, 0, 100);
  int duty = map(speed, 0, 100, 0, 255);
  ledcWrite(pwmChannel, duty);
}

// V2: Tombol Stop motor
BLYNK_WRITE(V2) {
  if (param.asInt()) {
    ledcWrite(pwmChannel, 0);
  }
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(100);

  // --- Motor ---
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  digitalWrite(motor1Pin1, HIGH);   // arah putar maju
  digitalWrite(motor1Pin2, LOW);

  ledcSetup(pwmChannel, freq, resolution);
  ledcAttachPin(enable1Pin, pwmChannel);
  ledcWrite(pwmChannel, 0);          // motor mati saat boot

  // --- Encoder ---
  pinMode(pin_rpm, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(pin_rpm), isr_encoder, RISING);

  // --- Blynk Edgent (WiFi provisioning + OTA + cloud) ---
  BlynkEdgent.begin();

  // Timer baca RPM tiap 1 detik
  motorTimer.setInterval(1000L, readRPM);
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  // Jalankan event loop Blynk Edgent (wajib setiap loop)
  BlynkEdgent.run();

  // Timer RPM
  motorTimer.run();
}

/*
  iMCLab + ESP32 + Blynk IoT — Motor Interface Focus
  Modul 03: Pemrograman iMCLab Berbasis Blynk

  Fungsi: Antarmuka motor sederhana via Blynk.
  Fitur: Tombol ON/OFF, slider PWM, baca RPM, kontrol arah motor.
  Cocok untuk demonstrasi dasar sebelum PID full dikembangkan.

  Template Blynk: TMPL6Zh3pGdg3 — "Tes"
  Auth Token: MyyOkh_U32gbaUPcuatlwUkHuwvs7h7n
*/

// ============================================================
// KONFIGURASI BLYNK & WIFI
// ============================================================
#define BLYNK_TEMPLATE_ID "TMPL6Zh3pGdg3"
#define BLYNK_TEMPLATE_NAME "Tes"
#define BLYNK_AUTH_TOKEN "MyyOkh_U32gbaUPcuatlwUkHuwvs7h7n"

// Konfigurasi Wi-Fi (ubah sesuai jaringan lokal)
char ssid[] = "AlookA";
char pass[] = "alookacafe012";

// ============================================================
// PIN MAPPING MOTOR & ENCODER
// ============================================================
int ledPin = 2;  // LED indikator onboard

int motor1Pin1 = 27;  // Motor Driver L298N — Arah maju
int motor1Pin2 = 26;  // Motor Driver L298N — Arah mundur
int enable1Pin = 12;  // PWM Enable motor

const byte pin_rpm = 13;  // Sensor Encoder (Interrupt)

// ============================================================
// PWM PROPERTIES
// ============================================================
const int freq = 30000;      // 30 kHz
const int pwmChannel = 0;    // LEDC channel 0
const int resolution = 8;    // 8-bit (0-255)

int dutyCycle = 200;         // Duty cycle default (0-255)
bool motorEnable = false;    // Status motor (ON/OFF)

// ============================================================
// VARIABEL RPM & ENCODER
// ============================================================
const int HOLES = 2;         // Piringan encoder: 2 lubang
volatile unsigned int rev = 0;   // Total pulsa counter
volatile unsigned long lastPulseTime = 0;
const unsigned long DEBOUNCE_US = 500;

float rpm = 0.0;
unsigned long old_time = 0;

// ============================================================
// STRING BUFFER SERIAL
// ============================================================
String inputString = "";         // Buffer untuk input serial
bool stringComplete = false;   // Flag ketika baris selesai diterima

// ============================================================
// BLYNK TIMER
// ============================================================
BlynkTimer timer;

// ============================================================
// ISR ENCODER
// ============================================================
void IRAM_ATTR isr() {
  unsigned long now = micros();

  if (now - lastPulseTime > DEBOUNCE_US) {
    rev++;
    lastPulseTime = now;
  }
}

// ============================================================
// SYNC SETELUH RECONNECT BLYNK
// ============================================================
BLYNK_CONNECTED() {
  Blynk.syncVirtual(V0);  // Setpoint
  Blynk.syncVirtual(V1);  // RPM
  Blynk.syncVirtual(V2);  // PWM output
  Blynk.syncVirtual(V3);  // Motor status
}

// ============================================================
// HITUNG RPM SETELAK 1 DETIK
// ============================================================
void hitungRPM() {
  unsigned long cur_time = millis();

  if (cur_time - old_time >= 1000) {
    detachInterrupt(digitalPinToInterrupt(pin_rpm));

    float rot_per_sec = (float)rev / (float)HOLES;
    rpm = rot_per_sec * 60.0;

    rev = 0;
    old_time = millis();

    attachInterrupt(
      digitalPinToInterrupt(pin_rpm),
      isr,
      FALLING);
  }
}

// ============================================================
// TERAPILASI PWM KE MOTOR
// ============================================================
void applyMotor() {
  digitalWrite(motor1Pin1, HIGH);
  digitalWrite(motor1Pin2, LOW);

  ledcWrite(pwmChannel, dutyCycle);

  digitalWrite(ledPin, dutyCycle > 0 ? HIGH : LOW);

  // Sinkronisasi ke Blynk Virtual Pins
  Blynk.virtualWrite(V1, rpm);      // V1: RPM aktual
  Blynk.virtualWrite(V2, dutyCycle); // V2: Output PWM (0-255)
  Blynk.virtualWrite(V3, dutyCycle > 0); // V3: Motor status
}

// ============================================================
// KIRIM DATA KE BLYK SETELAK 1 DETIK
// ============================================================
void kirimKeBlynk() {
  Blynk.virtualWrite(V0, 0);  // Setpoint (default 0)
  Blynk.virtualWrite(V1, rpm);    // V1: RPM aktual
  Blynk.virtualWrite(V2, dutyCycle); // V2: Output PWM (0-255)
  Blynk.virtualWrite(V3, motorEnable); // V3: Motor ON (1) / OFF (0)
}

// ============================================================
// BLYNK WRITE HANDLERS
// ============================================================

// V2: Slider PWM dari Blynk App
// Nilai yang dikirim biasanya 0-1023 atau 0-255 tergantung konfigurasi app
BLYNK_WRITE(V2) {
  int val = param.asInt();
  dutyCycle = constrain(val, 0, 255);
  motorEnable = (dutyCycle > 0);
  applyMotor();

  Serial.print("PWM dari Blynk = ");
  Serial.println(dutyCycle);
}

// V3: Toggle Motor ON/OFF dari Blynk App
BLYNK_WRITE(V3) {
  motorEnable = param.asInt();

  if (motorEnable) {
    if (dutyCycle == 0) {
      dutyCycle = 200;  // Default 200 saat dinyalakan
    }
  } else {
    dutyCycle = 0;
  }

  applyMotor();

  Serial.print("Motor ");
  Serial.println(motorEnable ? "ON" : "OFF");
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  // Mulai Serial Monitor untuk debugging
  Serial.begin(115200);

  // Konfigurasi GPIO
  pinMode(ledPin, OUTPUT);
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(enable1Pin, OUTPUT);
  pinMode(pin_rpm, INPUT_PULLUP);

  // Setup LEDC PWM untuk kontrol kecepatan motor
  ledcSetup(pwmChannel, freq, resolution);
  ledcAttachPin(enable1Pin, pwmChannel);

  // Set arah motor awal (maju) dan matikan (PWM = 0)
  digitalWrite(motor1Pin1, HIGH);
  digitalWrite(motor1Pin2, LOW);
  ledcWrite(pwmChannel, 0);
  digitalWrite(ledPin, LOW);

  // Inisialisasi waktu hitung RPM
  old_time = millis();

  // Attach interrupt encoder ke pin 13 (FALLING edge)
  attachInterrupt(digitalPinToInterrupt(pin_rpm), isr, FALLING);

  // Koneksi ke WiFi
  WiFi.begin(ssid, pass);

  // Menunggu hingga WiFi terhubung
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  // Koneksi ke Blynk Cloud
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Setup timer: kirim data ke Blynk setiap 1000 ms (1 Hz)
  timer.setInterval(1000L, kirimKeBlynk);

  // Print status awal ke Serial
  Serial.println("================================");
  Serial.println("iMCLab + Blynk (Motor Interface)");
  Serial.println("================================");
  Serial.println("V2 = Slider PWM (0-255)");
  Serial.println("V3 = Tombol ON/OFF Motor");
  Serial.println("V1 = RPM Aktual");
  Serial.println("V0 = Setpoint (opsional)");
  Serial.println("================================");
  Serial.println("1 = Motor ON");
  Serial.println("0 = Motor OFF");
  Serial.println("+ = PWM naik +10");
  Serial.println("- = PWM turun -10");
  Serial.println("PWM:200");
  Serial.println("R = lihat RPM");
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  // Wajib menjalankan Blynk.run() setiap loop
  Blynk.run();

  // Jalankan timer Blynk (untuk kirim data periodik & cek event)
  timer.run();

  // Hitung RPM setiap iterasi (difilter oleh timer 1 detik)
  hitungRPM();

  // Baca input dari Serial Monitor (command manual)
  while (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      inputString.trim();

      if (inputString.startsWith("PWM:")) {
        int val = inputString.substring(4).toInt();
        val = constrain(val, 0, 255);
        dutyCycle = val;
        motorEnable = (dutyCycle > 0);
        applyMotor();
        Serial.print("Set PWM manual: ");
        Serial.println(dutyCycle);
      }
      else if (inputString == "1") {
        if (dutyCycle == 0) dutyCycle = 200;
        motorEnable = true;
        applyMotor();
        Serial.println("Motor ON (manual)");
      }
      else if (inputString == "0") {
        dutyCycle = 0;
        motorEnable = false;
        applyMotor();
        Serial.println("Motor OFF (manual)");
      }
      else if (inputString == "+") {
        dutyCycle += 10;
        if (dutyCycle > 255) dutyCycle = 255;
        motorEnable = true;
        applyMotor();
        Serial.print("PWM naik: ");
        Serial.println(dutyCycle);
      }
      else if (inputString == "-") {
        dutyCycle -= 10;
        if (dutyCycle < 0) dutyCycle = 0;
        motorEnable = (dutyCycle > 0);
        applyMotor();
        Serial.print("PWM turun: ");
        Serial.println(dutyCycle);
      }
      else if (inputString == "R" || inputString == "r") {
        Serial.print("RPM = ");
        Serial.print(rpm, 1);
        Serial.print(" | PWM = ");
        Serial.println(dutyCycle);
      }

      inputString = "";
    }
    else {
      inputString += c;
    }
  }
}
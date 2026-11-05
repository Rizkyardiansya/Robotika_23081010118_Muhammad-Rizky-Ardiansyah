/*
  iMCLab — Basic Motor On/Off Control
  Modul 01: Pemrograman Basic Robotika dengan Kit iMCLab

  Fungsi: Mengendalikan motor DC secara on/off (maju, mundur, stop) serta LED indikator.
  Pin mapping Kit iMCLab:
    - Motor IN1 : GPIO 27  (arah maju)
    - Motor IN2 : GPIO 26  (arah mundur)
    - Motor EN  : GPIO 12  (PWM Enable, set HIGH saat aktif)
    - LED       : GPIO 2   (Indikator aktivitas motor)

  Board: DOIT ESP32 DEVKIT V1
  Serial Monitor: 115200 baud
*/

// Pin mapping iMCLab
const int motor1Pin1 = 27;  // IN1 — arah maju
const int motor1Pin2 = 26;  // IN2 — arah mundur
const int enable1Pin = 12;  // EN  — PWM Enable
const int ledPin     = 2;   // LED Indikator

// Interval tiap aksi (ms)
const unsigned long INTERVAL = 2000;

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    ; // tunggu Serial terhubung
  }

  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(enable1Pin, OUTPUT);
  pinMode(ledPin, OUTPUT);

  // Inisialisasi: Motor STOP dan LED OFF
  digitalWrite(motor1Pin1, LOW);
  digitalWrite(motor1Pin2, LOW);
  digitalWrite(enable1Pin, LOW);
  digitalWrite(ledPin, LOW);

  Serial.println("=== iMCLab Basic Motor On/Off Test ===");
  Serial.println("Kondisi Awal: Motor STOP & LED OFF");
}

void loop() {
  // ---- 1. MOTOR MAJU ----
  digitalWrite(motor1Pin1, HIGH);
  digitalWrite(motor1Pin2, LOW);
  digitalWrite(enable1Pin, HIGH);
  digitalWrite(ledPin, HIGH);
  Serial.println("[STATUS] Motor: MAJU | LED: ON");
  delay(INTERVAL);

  // ---- 2. MOTOR MUNDUR ----
  digitalWrite(motor1Pin1, LOW);
  digitalWrite(motor1Pin2, HIGH);
  digitalWrite(enable1Pin, HIGH);
  digitalWrite(ledPin, HIGH);
  Serial.println("[STATUS] Motor: MUNDUR | LED: ON");
  delay(INTERVAL);

  // ---- 3. MOTOR STOP ----
  digitalWrite(motor1Pin1, LOW);
  digitalWrite(motor1Pin2, LOW);
  digitalWrite(enable1Pin, LOW);
  digitalWrite(ledPin, LOW);
  Serial.println("[STATUS] Motor: STOP | LED: OFF");
  delay(INTERVAL);
}
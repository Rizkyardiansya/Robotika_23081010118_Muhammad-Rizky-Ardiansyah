/*
  iMCLab + ESP32 + Blynk IoT — PID Control Focus
  Modul 03: Pemrograman iMCLab Berbasis Blynk

  Fungsi: Kontrol PID dengan antarmuka Blynk via Wi-Fi.
  ESP32 berfungsi sebagai slave: baca encoder, kirim RPM, terima perintah PWM dari Blynk.
  Python (Modul 02) atau Blynk Cloud menjalankan algoritma PID lengkap.

  Template Blynk: TMPL6MgWJG5p9 — "IMCLab Blynk Controller"
  Auth Token: nZIRtRhvGxI08jLL47gmPFF6aHUiow5B
*/

// ============================================================
// KONFIGURASI BLYNK & WIFI
// ============================================================
#define BLYNK_TEMPLATE_ID "TMPL6MgWJG5p9"
#define BLYNK_TEMPLATE_NAME "IMCLab Blynk Controller"
#define BLYNK_AUTH_TOKEN "nZIRtRhvGxI08jLL47gmPFF6aHUiow5B"

// Konfigurasi Wi-Fi (ubah sesuai jaringan lokal)
char ssid[] = "ayam goreng";
char pass[] = "12345678";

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
// ISR ENCODER (Rising/Falling edge)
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
  // Sync Virtual Pins ke Blynk Cloud agar nilai terbaru terkirim
  Blynk.syncVirtual(V0);  // Setpoint
  Blynk.syncVirtual(V1);  // RPM aktual
  Blynk.syncVirtual(V2);  // Output PWM
  Blynk.syncVirtual(V3);  // Status motor
}

// ============================================================
// HITUNG RPM (Setiap 1 detik)
// ============================================================
void hitungRPM() {
  unsigned long cur_time = millis();

  if (cur_time - old_time >= 1000) {
    detachInterrupt(digitalPinToInterrupt(pin_rpm));

    float rot_per_sec = (float)rev / (float)HOLES;
    rpm = rot_per_sec * 60.0;  // konversi ke RPM

    rev = 0;
    old_time = millis();

    attachInterrupt(
      digitalPinToInterrupt(pin_rpm),
      isr,
      FALLING);  // Ganti ke FALLING sesuai desain encoder
  }
}

// ============================================================
// TERAPLIKASI PWM KE MOTOR
// ============================================================
void applyMotor() {
  // Set arah motor (selalu maju untuk modul ini)
  digitalWrite(motor1Pin1, HIGH);
  digitalWrite(motor1Pin2, LOW);

  // Terapkan PWM duty cycle (0-255)
  ledcWrite(pwmChannel, dutyCycle);

  // LED indikator: nyala kalau motor bergerak
  digitalWrite(ledPin, dutyCycle > 0 ? HIGH : LOW);

  // Sinkronisasi data ke Blynk Virtual Pins
  Blynk.virtualWrite(V1, rpm);      // V1: RPM aktual
  Blynk.virtualWrite(V2, dutyCycle); // V2: Output PWM (0-255)
  Blynk.virtualWrite(V3, dutyCycle > 0); // V3: Motor ON (1) / OFF (0)
}

// ============================================================
// KIRIM DATA KE BLYK (Setiap 1 detik via timer)
// ============================================================
void kirimKeBlynk() {
  Blynk.virtualWrite(V0, 0);  // Setpoint (kosong/dikontrol Python)
  Blynk.virtualWrite(V1, rpm);    // V1: RPM aktual (float)
  Blynk.virtualWrite(V2, dutyCycle); // V2: Output PWM (0-255)
  Blynk.virtualWrite(V3, motorEnable); // V3: Status motor (0/1)
}

// ============================================================
// BLYNK VIRTUAL WRITE HANDLERS
// ============================================================

// V0: Setpoint dari Blynk App / Python (RPM target)
// Biasanya diisi oleh Python (Modul 2) atau slider manual di app
BLYNK_WRITE(V0) {
  int sp = param.asInt();  // Setpoint RPM dari antarmuka
  // Catatan: Setpoint full PID dihitung di Python (Modul 2).
  // Di sini hanya menyimpan nilai untuk referensi.
  // Jika ingin kontrol PWM langsung dari Blynk, gunakan V2 saja.
}

// V4: Konstanta Kp (jika ingin tuning PID dari Blynk App)
// Dihentikan sementara: PID dihitung di Python/Notebook
/* BLYNK_WRITE(V4) {
  float Kp_baru = param.asFloat();
  // TODO: Kirim ke Python via serial atau implementasi PID onboard
} */

// V5: Konstanta Ki
/* BLYNK_WRITE(V5) {
  float Ki_baru = param.asFloat();
} */

// V6: Konstanta Kd
/* BLYNK_WRITE(V6) {
  float Kd_baru = param.asFloat();
} */

// ============================================================
// BLYNK WRITE: PWM DARI SLIDER (V2)
// ============================================================
BLYNK_WRITE(V2) {
  // Baca nilai dari slider Blynk App (0-100% atau 0-255)
  int val = param.asInt();

  // Map nilai 0-100 menjadi 0-255 jika slider diapp di-set begitu
  // Atau langsung gunakan 0-255 jika dikonfigurasi sedemikian
  dutyCycle = constrain(val, 0, 255);

  motorEnable = (dutyCycle > 0);

  applyMotor();

  // Print status ke Serial Monitor
  Serial.print("PWM dari Blynk = ");
  Serial.println(dutyCycle);
}

// ============================================================
// BLYNK WRITE: TOGGLE MOTOR ON/OFF (V3)
// ============================================================
BLYNK_WRITE(V3) {
  motorEnable = param.asInt();

  if (motorEnable) {
    if (dutyCycle == 0) {
      dutyCycle = 200;  // Default duty cycle saat dinyalakan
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
  // Mulai komunikasi serial
  Serial.begin(115200);

  // Konfigurasi GPIO
  pinMode(ledPin, OUTPUT);
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(enable1Pin, OUTPUT);
  pinMode(pin_rpm, INPUT_PULLUP);

  // Setup LEDC PWM
  ledcSetup(pwmChannel, freq, resolution);
  ledcAttachPin(enable1Pin, pwmChannel);

  // Setup arah motor awal (maju) dan matikan (PWM = 0)
  digitalWrite(motor1Pin1, HIGH);
  digitalWrite(motor1Pin2, LOW);
  ledcWrite(pwmChannel, 0);
  digitalWrite(ledPin, LOW);

  // Inisialisasi variabel waktu RPM
  old_time = millis();

  // Attach interrupt encoder ke pin 13 (FALLING edge)
  attachInterrupt(digitalPinToInterrupt(pin_rpm), isr, FALLING);

  // Koneksi ke WiFi dan Blynk
  WiFi.begin(ssid, pass);

  // Menunggu koneksi WiFi
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  // Menghubungkan ke Blynk Cloud
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Setup timer kirim data ke Blynk setiap 1000 ms (1 Hz)
  timer.setInterval(1000L, kirimKeBlynk);

  // Print status awal
  Serial.println("================================");
  Serial.println("iMCLab + Blynk Ready");
  Serial.println("================================");
  Serial.println("V2 = Slider PWM (0-255)");
  Serial.println("V3 = Toggle Motor ON/OFF");
  Serial.println("V0 = Setpoint (dihubungkan ke Python)");
  Serial.println("V1 = RPM Aktual");
  Serial.println("V2 = Output PWM");
  Serial.println("V3 = Motor Status");
  Serial.println("================================");
  Serial.println("1 = Motor ON");
  Serial.println("0 = Motor OFF");
  Serial.println("+ = PWM naik +10");
  Serial.println("- = PWM turun -10");
  Serial.println("PWM:200");
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  // Jalankan event loop Blynk (wajib setiap loop)
  Blynk.run();

  // Jalankan timer Blynk (untuk kirim data periodik)
  timer.run();

  // Hitung RPM setiap 1 detik
  hitungRPM();

  // Baca input dari Serial Monitor (command manual)
  // (Logika serial mirip seperti Modul 01/02)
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
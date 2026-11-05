/*
  iMCLab — PID Motor Speed Control (Onboard ESP32)
  Modul 01: Pemrograman Basic Robotika dengan Kit iMCLab

  Fungsi: Kontrol kecepatan motor DC menggunakan algoritma PID berbasis sensor
  encoder (RPM feedback). Perhitungan PID dilakukan onboard ESP32 tanpa komputer.
  
  Pin mapping Kit iMCLab:
    - Motor IN1 : GPIO 27   (arah maju)
    - Motor IN2 : GPIO 26   (arah mundur)
    - Motor EN  : GPIO 12   (PWM Enable, channel 1)
    - Encoder   : GPIO 13   (RPM sensor, INT RISING)
    - LED       : GPIO 2    (Indikator status)

  Board: DOIT ESP32 DEVKIT V1
  Serial Monitor: 115200 baud
*/

// ============================================================
// PIN MAPPING & KONSTANTA HARDWARE
// ============================================================
const int motor1Pin1 = 27;    // Motor arah maju
const int motor1Pin2 = 26;    // Motor arah mundur
const int enable1Pin = 12;    // Motor PWM Enable
const int ledPin     = 2;     // LED indikator
const byte pin_rpm   = 13;    // Encoder RPM sensor

// PWM Configuration
const int freq       = 30000; // Frekuensi PWM 30 kHz
const int pwmChannel = 1;     // LEDC channel 1
const int resolution = 8;     // 8-bit (0-255)
const int baudRate   = 115200;

// ============================================================
// VARIABEL GLOBAL: RPM MEASUREMENT
// ============================================================
volatile unsigned long rev = 0;        // Total pulse count
unsigned long last_rev_count = 0;      // Pulsa sebelumnya
unsigned long last_rpm_time = 0;       // Waktu perhitungan RPM terakhir
float rpm = 0;                         // RPM terukur
float rpm_filtered = 0;                // RPM setelah filter low-pass

// ============================================================
// VARIABEL GLOBAL: PID CONTROL
// ============================================================
float setpoint = 100;                  // Target RPM (default 100)
float pv = 0;                          // Process variable (current RPM)
float pv_last = 0;                     // RPM sebelumnya
float ierr = 0;                        // Integral error accumulator
float dt = 0;                          // Time step (detik)
int op = 0;                            // Output PWM (0-255)

// PID Tuning Parameters (mulai dengan nilai konservatif)
float Kc = 0.8;    // Proportional gain (controller gain)
float tauI = 5.0;  // Integral time constant (detik)
float tauD = 0.5;  // Derivative time constant (detik)

// Anti-windup limits
const float ophi = 255;  // Max PWM
const float oplo = 0;    // Min PWM

// Timing
unsigned long ts = 0, new_ts = 0;

// ============================================================
// INTERRUPT SERVICE ROUTINE: Encoder Pulse Counter
// ============================================================
void IRAM_ATTR isr() {
  rev++;  // Increment pulse counter setiap ada rising edge
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  ts = millis();
  
  Serial.begin(baudRate);
  while (!Serial) {
    ; // Tunggu Serial terhubung
  }

  // Setup GPIO pins
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(enable1Pin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(pin_rpm, INPUT_PULLUP);

  // Setup LEDC PWM
  ledcSetup(pwmChannel, freq, resolution);
  ledcAttachPin(enable1Pin, pwmChannel);

  // Setup Interrupt: Encoder pada pin 13, RISING edge
  attachInterrupt(digitalPinToInterrupt(pin_rpm), isr, RISING);

  // Inisialisasi motor: arah maju, PWM = 0
  digitalWrite(motor1Pin1, HIGH);
  digitalWrite(motor1Pin2, LOW);
  ledcWrite(pwmChannel, 0);
  digitalWrite(ledPin, LOW);

  // Inisialisasi waktu RPM
  last_rpm_time = millis();

  // Pesan awal di Serial
  Serial.println("================================");
  Serial.println("iMCLab PID Motor Speed Control");
  Serial.println("================================");
  Serial.println("Perintah:");
  Serial.println("  SPxxx  -> Set setpoint (contoh: SP500 -> 500 RPM)");
  Serial.println("  Kpxxx  -> Set Kc (contoh: Kp0.5)");
  Serial.println("  Kixxx  -> Set tauI (contoh: Ki3.0)");
  Serial.println("  Kdxxx  -> Set tauD (contoh: Kd0.3)");
  Serial.println("================================");
  Serial.print("Initial Setpoint: ");
  Serial.println(setpoint);
}

// ============================================================
// PERHITUNGAN RPM
// ============================================================
void calculateRPM() {
  unsigned long current_time = millis();
  unsigned long time_elapsed = current_time - last_rpm_time;
  
  // Hitung RPM setiap 1 detik
  if (time_elapsed >= 1000) {
    noInterrupts();  // Disable interrupt saat membaca
    unsigned long current_rev = rev;
    interrupts();    // Re-enable interrupt
    
    // Kalkulasi: encoder piringan 2 lubang
    int holes = 2;
    float rotations = (float)(current_rev - last_rev_count) / holes;
    rpm = (rotations * 60000.0) / time_elapsed;
    
    // Low-pass filter: RPM_filtered = 0.7 * RPM_lalu + 0.3 * RPM_baru
    rpm_filtered = 0.7 * rpm_filtered + 0.3 * rpm;
    
    last_rev_count = current_rev;
    last_rpm_time = current_time;
  }
}

// ============================================================
// KONTROL SERIAL: Parse dan update parameter PID
// ============================================================
void handleSerialInput() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    if (cmd.startsWith("SP")) {
      // Set setpoint: SPxxx
      float val = cmd.substring(2).toFloat();
      if (val >= 0 && val <= 5000) {
        setpoint = val;
        Serial.print("Setpoint updated: ");
        Serial.println(setpoint);
      } else {
        Serial.println("Error: Setpoint harus 0-5000");
      }
    }
    else if (cmd.startsWith("Kp")) {
      // Set proportional gain: Kpxxx
      float val = cmd.substring(2).toFloat();
      if (val >= 0) {
        Kc = val;
        Serial.print("Kc updated: ");
        Serial.println(Kc);
      } else {
        Serial.println("Error: Kc harus >= 0");
      }
    }
    else if (cmd.startsWith("Ki")) {
      // Set integral time: Kixxx
      float val = cmd.substring(2).toFloat();
      if (val >= 0.1) {
        tauI = val;
        Serial.print("tauI updated: ");
        Serial.println(tauI);
      } else {
        Serial.println("Error: tauI harus >= 0.1");
      }
    }
    else if (cmd.startsWith("Kd")) {
      // Set derivative time: Kdxxx
      float val = cmd.substring(2).toFloat();
      if (val >= 0) {
        tauD = val;
        Serial.print("tauD updated: ");
        Serial.println(tauD);
      } else {
        Serial.println("Error: tauD harus >= 0");
      }
    }
  }
}

// ============================================================
// ALGORITMA PID
// ============================================================
float pid(float sp, float pv, float pv_last, float& ierr, float dt) {
  // Kalkulasi koefisien PID dari tuning parameters
  float KP = Kc;
  float KI = Kc / tauI;
  float KD = Kc * tauD;
  
  // Hitung error
  float error = sp - pv;
  
  // Accumulate integral error
  ierr = ierr + KI * error * dt;
  
  // Hitung derivative dari process variable (tidak dari error)
  float dpv = (pv - pv_last) / dt;
  
  // Komponen PID
  float P = KP * error;
  float I = ierr;
  float D = -KD * dpv;
  
  // Total output
  float output = P + I + D;
  
  // Anti-reset windup: jika output out of bounds, kurangi integral
  if ((output < oplo) || (output > ophi)) {
    ierr = ierr - KI * error * dt;
    output = max(oplo, min(ophi, output));
  }
  
  return output;
}

// ============================================================
// CETAK DATA (debug)
// ============================================================
void printDebugData() {
  Serial.print("SP:");
  Serial.print(setpoint);
  Serial.print(" | PV:");
  Serial.print(rpm_filtered);
  Serial.print(" | PWM:");
  Serial.print(op);
  Serial.print(" | Kc:");
  Serial.print(Kc);
  Serial.print(" | tauI:");
  Serial.print(tauI);
  Serial.print(" | tauD:");
  Serial.println(tauD);
}

// ============================================================
// MAIN LOOP
// ============================================================
void loop() {
  new_ts = millis();
  
  // Hitung RPM setiap 1 detik
  calculateRPM();
  
  // Handle Serial command
  handleSerialInput();
  
  // Eksekusi PID control setiap 1 detik
  if (new_ts - ts >= 1000) {
    pv = rpm_filtered;  // Gunakan filtered RPM untuk stability
    dt = (new_ts - ts) / 1000.0;
    ts = new_ts;
    
    // Panggil PID controller
    op = (int)pid(setpoint, pv, pv_last, ierr, dt);
    
    // Pastikan PWM dalam range valid
    op = constrain(op, 0, 255);
    
    // Terapkan PWM ke motor
    ledcWrite(pwmChannel, op);
    
    // Update last PV untuk derivative term
    pv_last = pv;
    
    // LED indikator: nyala kalau motor bergerak
    digitalWrite(ledPin, (op > 0) ? HIGH : LOW);
    
    // Print debug info
    printDebugData();
  }
  
  delay(10);  // Small delay to prevent overwhelming serial
}

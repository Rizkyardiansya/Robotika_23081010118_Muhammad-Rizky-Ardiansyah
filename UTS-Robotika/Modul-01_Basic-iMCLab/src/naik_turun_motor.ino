/*
  iMCLab — Naik Turun Motor (PWM Speed Control)
  Modul 01: Pemrograman Basic Robotika dengan Kit iMCLab

  Fungsi: Mengendalikan kecepatan motor DC secara progresif menggunakan PWM
  (Pulse Width Modulation). Kecepatan dapat diatur via Serial atau secara otomatis.
  
  Pin mapping Kit iMCLab:
    - Motor IN1 : GPIO 27   (arah maju)
    - Motor IN2 : GPIO 26   (arah mundur)
    - Motor EN  : GPIO 12   (PWM Enable, channel 1)
    - LED       : GPIO 2    (Indikator status)

  Board: DOIT ESP32 DEVKIT V1
  Serial Monitor: 115200 baud
  
  Mode operasi:
    - AUTO: Naik-turun PWM otomatis setiap 500ms
    - Manual: Kontrol via Serial ('+' = naik, '-' = turun, 'PWM:xxx' = set)
*/

// ============================================================
// PIN MAPPING & KONSTANTA HARDWARE
// ============================================================
const int motor1Pin1  = 27;  // Motor arah maju
const int motor1Pin2  = 26;  // Motor arah mundur
const int enable1Pin  = 12;  // Motor PWM Enable
const int ledPin      = 2;   // LED indikator
const int baudRate    = 115200;

// PWM Configuration
const int freq        = 30000;  // Frekuensi PWM 30 kHz
const int pwmChannel  = 1;      // LEDC channel 1
const int resolution  = 8;      // 8-bit (0-255)

// ============================================================
// VARIABEL GLOBAL
// ============================================================
int dutyCycle = 0;              // PWM duty cycle saat ini (0-255)
const int DUTY_STEP = 10;       // Step naik/turun PWM
const int DUTY_MIN = 0;
const int DUTY_MAX = 255;
const int DELAY_MS = 500;       // Delay antar step dalam ms

enum OpMode { MODE_AUTO, MODE_MANUAL };
OpMode mode = MODE_AUTO;        // Mode operasi awal

String inputBuffer = "";        // Buffer untuk Serial input

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(baudRate);
  while (!Serial) {
    ; // Tunggu Serial terhubung
  }

  // Setup GPIO
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(enable1Pin, OUTPUT);
  pinMode(ledPin, OUTPUT);

  // Setup PWM
  ledcSetup(pwmChannel, freq, resolution);
  ledcAttachPin(enable1Pin, pwmChannel);

  // Inisialisasi: motor maju, PWM = 0
  digitalWrite(motor1Pin1, HIGH);
  digitalWrite(motor1Pin2, LOW);
  ledcWrite(pwmChannel, 0);
  digitalWrite(ledPin, LOW);

  // Pesan startup
  Serial.println("================================");
  Serial.println("iMCLab Motor Speed Control");
  Serial.println("================================");
  Serial.println("Mode: AUTO (naik-turun otomatis)");
  Serial.println();
  Serial.println("Perintah Serial:");
  Serial.println("  +         -> Naikkan PWM (+10)");
  Serial.println("  -         -> Turunkan PWM (-10)");
  Serial.println("  PWM:xxx   -> Set PWM langsung (0-255)");
  Serial.println("  AUTO      -> Switch ke mode AUTO");
  Serial.println("  MANUAL    -> Switch ke mode MANUAL");
  Serial.println("================================");
}

// ============================================================
// KONTROL MOTOR: Terapkan PWM dan indikator LED
// ============================================================
void applyMotor() {
  // Pastikan PWM dalam range
  dutyCycle = constrain(dutyCycle, DUTY_MIN, DUTY_MAX);
  
  // Terapkan PWM
  ledcWrite(pwmChannel, dutyCycle);
  
  // LED nyala jika motor bergerak
  digitalWrite(ledPin, (dutyCycle > 0) ? HIGH : LOW);
  
  // Kirim status ke Serial
  Serial.print("PWM: ");
  Serial.print(dutyCycle);
  Serial.print(" | Persentase: ");
  Serial.print((dutyCycle * 100) / 255);
  Serial.println("%");
}

// ============================================================
// HANDLE SERIAL INPUT
// ============================================================
void handleSerialInput() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    
    // End-of-line detected
    if (c == '\n' || c == '\r') {
      inputBuffer.trim();
      
      if (inputBuffer.length() == 0) {
        return; // Abaikan input kosong
      }
      
      // Parse command
      if (inputBuffer == "+") {
        // Naikkan kecepatan
        dutyCycle += DUTY_STEP;
        if (dutyCycle > DUTY_MAX) dutyCycle = DUTY_MAX;
        Serial.print("[MANUAL] Naik: ");
        applyMotor();
        mode = MODE_MANUAL;
      }
      else if (inputBuffer == "-") {
        // Turunkan kecepatan
        dutyCycle -= DUTY_STEP;
        if (dutyCycle < DUTY_MIN) dutyCycle = DUTY_MIN;
        Serial.print("[MANUAL] Turun: ");
        applyMotor();
        mode = MODE_MANUAL;
      }
      else if (inputBuffer.startsWith("PWM:")) {
        // Set PWM langsung
        int val = inputBuffer.substring(4).toInt();
        if (val >= 0 && val <= 255) {
          dutyCycle = val;
          Serial.print("[MANUAL] Set PWM: ");
          applyMotor();
          mode = MODE_MANUAL;
        } else {
          Serial.println("[ERROR] PWM harus 0-255");
        }
      }
      else if (inputBuffer == "AUTO") {
        mode = MODE_AUTO;
        dutyCycle = 0;
        applyMotor();
        Serial.println("[MODE] Beralih ke AUTO");
      }
      else if (inputBuffer == "MANUAL") {
        mode = MODE_MANUAL;
        Serial.println("[MODE] Beralih ke MANUAL");
      }
      else {
        Serial.print("[ERROR] Perintah tidak dikenal: ");
        Serial.println(inputBuffer);
      }
      
      inputBuffer = "";
    }
    else {
      // Accumulate karakter
      inputBuffer += c;
    }
  }
}

// ============================================================
// MODE AUTO: Naik-turun PWM otomatis
// ============================================================
void autoMode() {
  // Naikkan PWM dari 0 ke 255
  for (int pwm = 0; pwm <= 255; pwm += DUTY_STEP) {
    dutyCycle = pwm;
    applyMotor();
    delay(DELAY_MS);
    handleSerialInput();  // Cek command saat tunggu
  }

  // Turunkan PWM dari 255 ke 0
  for (int pwm = 255; pwm >= 0; pwm -= DUTY_STEP) {
    dutyCycle = pwm;
    applyMotor();
    delay(DELAY_MS);
    handleSerialInput();  // Cek command saat tunggu
  }
}

// ============================================================
// MAIN LOOP
// ============================================================
void loop() {
  if (mode == MODE_AUTO) {
    autoMode();
  }
  else if (mode == MODE_MANUAL) {
    handleSerialInput();
    delay(50);  // Polling delay saat manual mode
  }
}
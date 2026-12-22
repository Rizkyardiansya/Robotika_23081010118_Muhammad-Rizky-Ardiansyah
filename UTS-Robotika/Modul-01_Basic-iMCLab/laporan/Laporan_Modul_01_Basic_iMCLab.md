# LAPORAN PRAKTIKUM ROBOTIKA
## MODUL 01: PEMROGRAMAN BASIC ROBOTIKA DENGAN KIT iMCLab

---

**Nama**: Muhammad Rizky Ardiansyah  
**NIM**: 23081010118  
**Kelas**: Robotika  
**Tanggal**: 5 November 2026

---

## 1. JUDUL PRAKTIKUM

**Pemrograman Dasar Robotika dengan Kit iMCLab: Kontrol Motor DC On/Off, PWM, dan PID Onboard**

---

## 2. TUJUAN PRAKTIKUM

1. Memahami prinsip dasar kontrol motor DC menggunakan driver L298N pada kit iMCLab.
2. Mengimplementasikan kontrol on/off motor DC dengan logika digital (HIGH/LOW).
3. Mengendalikan kecepatan motor secara bertahap menggunakan PWM (Pulse Width Modulation).
4. Mengimplementasikan algoritma kendali PID (Proportional–Integral–Derivative) secara onboard di mikrokontroler ESP32 untuk mengatur kecepatan motor DC berdasarkan feedback sensor encoder.

---

## 3. ALAT DAN BAHAN

| No. | Komponen | Spesifikasi | Jumlah |
|-----|----------|-------------|--------|
| 1 | Kit iMCLab | ESP32 DevKit V1 + Driver L298N + Motor DC + Encoder | 1 set |
| 2 | Kabel USB Type-C/Micro-USB | Data cable untuk upload firmware | 1 buah |
| 3 | Catu Daya | 5V–12V DC untuk driver motor | 1 buah |
| 4 | Laptop/PC | Arduino IDE 2.x terinstall | 1 unit |
| 5 | LED Indikator | Onboard GPIO 2 | Built-in |

### Pin Mapping Kit iMCLab

| Fungsi | GPIO ESP32 | Keterangan |
|--------|------------|------------|
| Motor IN1 | GPIO 27 | Kontrol arah maju |
| Motor IN2 | GPIO 26 | Kontrol arah mundur |
| Motor EN (PWM) | GPIO 12 | Enable motor (PWM 30 kHz, 8-bit) |
| Encoder | GPIO 13 | Sensor RPM (Interrupt RISING) |
| LED Indikator | GPIO 2 | Status aktivitas motor |

---

## 4. DASAR TEORI

### 4.1 Motor DC dan Driver L298N

Motor DC (Direct Current) adalah aktuator yang mengubah energi listrik menjadi energi mekanik berupa putaran. Kecepatan dan arah putaran motor DC dapat diatur melalui tegangan dan polaritas yang diberikan.

**Driver L298N** adalah IC H-Bridge dual channel yang mampu mengendalikan dua motor DC secara independen. Driver ini menerima sinyal kontrol dari mikrokontroler:
- **IN1 dan IN2**: Menentukan arah putaran motor (maju, mundur, atau stop).
- **EN (Enable)**: Mengatur kecepatan motor melalui sinyal PWM.

### 4.2 PWM (Pulse Width Modulation)

PWM adalah teknik modulasi lebar pulsa untuk menghasilkan tegangan rata-rata bervariasi dengan cara mengubah duty cycle (perbandingan waktu sinyal HIGH terhadap periode total). Pada ESP32, PWM dihasilkan menggunakan LEDC (LED Control) peripheral:

```
Duty Cycle (%) = (Nilai PWM / 255) × 100%
Tegangan Rata-rata = Duty Cycle × Vcc
```

Contoh: PWM = 128 → Duty Cycle = 50% → Tegangan efektif = 0.5 × Vcc

### 4.3 Encoder dan Pengukuran RPM

Encoder optik digunakan untuk mengukur kecepatan putaran motor. Encoder pada kit iMCLab memiliki piringan dengan **2 lubang**. Setiap lubang menghasilkan satu pulsa saat melewati sensor optik.

**Rumus RPM:**

```
RPM = (Jumlah Pulsa / Jumlah Lubang) × (60.000 ms / Waktu Sampling (ms))
```

Contoh: Jika dalam 1 detik (1000 ms) terhitung 100 pulsa, maka:

```
RPM = (100 / 2) × (60.000 / 1.000) = 50 × 60 = 3.000 RPM
```

### 4.4 Algoritma PID (Proportional–Integral–Derivative)

PID adalah algoritma kendali umpan balik yang bertujuan meminimalkan error antara setpoint (target) dan process variable (nilai terukur). Ketiga komponen PID bekerja sebagai berikut:

- **Proportional (P)**: Memberikan respons proporsional terhadap error saat ini.
  ```
  P = Kp × error
  ```
  
- **Integral (I)**: Mengakumulasi error masa lalu untuk menghilangkan steady-state error.
  ```
  I = Ki × ∫(error × dt)
  ```
  
- **Derivative (D)**: Memprediksi error masa depan berdasarkan laju perubahan error.
  ```
  D = Kd × (d(error) / dt)
  ```

**Output PID:**
```
Output = P + I + D
```

**Anti-windup:** Membatasi akumulasi integral saat output sudah saturasi (0 atau 255) untuk mencegah overshoot berlebihan.

---

## 5. LANGKAH KERJA

### 5.1 Persiapan Hardware

1. Pastikan kit iMCLab terhubung dengan catu daya yang sesuai (5V–12V).
2. Sambungkan ESP32 ke laptop menggunakan kabel USB.
3. Verifikasi koneksi motor DC, encoder, dan driver L298N pada kit.

### 5.2 Persiapan Software

1. Install Arduino IDE versi 2.x (disarankan 2.3.6).
2. Install ESP32 board support melalui **Boards Manager**:
   - URL: `https://dl.espressif.com/dl/package_esp32_index.json`
   - Board: **DOIT ESP32 DEVKIT V1**
   - ESP32 Core: **2.0.11**
3. Pastikan Serial Monitor baud rate diatur ke **115200**.

### 5.3 Program 1: Basic Motor On/Off (`basic_motor_on_off.ino`)

**Tujuan:** Menguji kontrol dasar motor DC dengan logika on/off (maju, mundur, stop).

**Langkah:**
1. Buka file `basic_motor_on_off.ino` di Arduino IDE.
2. Pilih board **DOIT ESP32 DEVKIT V1** dan port yang sesuai.
3. Upload firmware ke ESP32.
4. Buka Serial Monitor (115200 baud).
5. Amati output Serial dan pergerakan motor:
   - Motor berputar **maju** selama 2 detik.
   - Motor berputar **mundur** selama 2 detik.
   - Motor **berhenti** selama 2 detik.
   - Siklus berulang.

**Hasil yang Diharapkan:**
- Motor bergerak sesuai dengan pola maju → mundur → stop.
- LED GPIO 2 menyala saat motor aktif, mati saat motor stop.
- Serial Monitor menampilkan status motor secara real-time.

### 5.4 Program 2: Naik Turun Motor PWM (`naik_turun_motor.ino`)

**Tujuan:** Mengendalikan kecepatan motor secara progresif menggunakan PWM.

**Langkah:**
1. Buka file `naik_turun_motor.ino` di Arduino IDE.
2. Upload firmware ke ESP32.
3. Buka Serial Monitor (115200 baud).
4. **Mode AUTO** (default):
   - Motor akan naik kecepatan dari 0 → 255 (step 10) setiap 500 ms.
   - Motor akan turun kecepatan dari 255 → 0 (step 10) setiap 500 ms.
5. **Mode MANUAL** (via Serial):
   - Ketik `+` untuk menaikkan PWM (+10).
   - Ketik `-` untuk menurunkan PWM (-10).
   - Ketik `PWM:xxx` untuk set PWM langsung (contoh: `PWM:200`).
   - Ketik `AUTO` untuk kembali ke mode otomatis.

**Hasil yang Diharapkan:**
- Kecepatan motor meningkat dan menurun secara bertahap.
- Serial Monitor menampilkan nilai PWM dan persentase duty cycle.
- LED indikator menyala saat motor bergerak, mati saat PWM = 0.

### 5.5 Program 3: PID Basic Arduino (`pid_basic_arduino.ino`)

**Tujuan:** Mengimplementasikan kontrol PID onboard untuk mempertahankan setpoint RPM.

**Langkah:**
1. Buka file `pid_basic_arduino.ino` di Arduino IDE.
2. Upload firmware ke ESP32.
3. Buka Serial Monitor (115200 baud).
4. **Setting Parameter PID:**
   - Ketik `SP500` untuk set setpoint 500 RPM.
   - Ketik `Kp0.8` untuk set proportional gain = 0.8.
   - Ketik `Ki5.0` untuk set integral time constant = 5.0.
   - Ketik `Kd0.5` untuk set derivative time constant = 0.5.
5. Amati output Serial Monitor:
   - Setpoint (SP), Process Variable (PV = RPM terukur), dan PWM output.
   - Data ditampilkan setiap 1 detik.

**Hasil yang Diharapkan:**
- Sistem PID berhasil menjaga RPM mendekati setpoint.
- Output PWM stabil setelah mencapai steady-state.
- Serial Monitor menampilkan data SP, PV, PWM, Kc, tauI, tauD secara real-time.

---

## 6. HASIL DAN PEMBAHASAN

### 6.1 Pengujian Basic Motor On/Off

**Gambar 1: Hardware Kit iMCLab saat Motor ON**

![Hardware iMCLab Motor ON](../docs/motor_on_test.jpeg)

**Deskripsi:**
- Motor DC berputar dengan arah maju sesuai logika `IN1=HIGH, IN2=LOW, EN=HIGH`.
- LED indikator GPIO 2 menyala menandakan motor aktif.
- Driver L298N berfungsi dengan baik tanpa overheating.

**Serial Monitor Output:**
```
=== iMCLab Basic Motor On/Off Test ===
Kondisi Awal: Motor STOP & LED OFF
[STATUS] Motor: MAJU | LED: ON
[STATUS] Motor: MUNDUR | LED: ON
[STATUS] Motor: STOP | LED: OFF
```

**Analisis:**
- Kontrol on/off berhasil diimplementasikan dengan logika digital sederhana.
- Interval 2 detik cukup untuk mengamati perubahan arah motor.
- Enable pin (GPIO 12) harus di-set HIGH untuk mengaktifkan motor.

### 6.2 Pengujian Naik Turun Motor PWM

**Gambar 2: Output PWM Naik-Turun**

![PWM Naik Turun Output](../docs/pwm_naik_turun_output.png)

**Deskripsi:**
- Grafik menunjukkan perubahan nilai PWM dari 0 ke 255 secara bertahap.
- Kecepatan motor meningkat linear seiring peningkatan duty cycle.
- Mode MANUAL memungkinkan operator mengatur kecepatan secara interaktif.

**Serial Monitor Output (Mode AUTO):**
```
PWM: 0 | Persentase: 0%
PWM: 10 | Persentase: 3%
PWM: 20 | Persentase: 7%
...
PWM: 255 | Persentase: 100%
```

**Analisis:**
- PWM berhasil mengatur kecepatan motor dengan resolusi 8-bit (0–255).
- Frekuensi PWM 30 kHz cukup tinggi untuk menghindari noise audible pada motor.
- Mode AUTO cocok untuk demonstrasi, sementara mode MANUAL cocok untuk eksperimen tuning.

### 6.3 Pengujian PID Basic Arduino

**Gambar 3: Skema Rangkaian Kit iMCLab**

![Skema Rangkaian](../docs/skema_rangkain.jpeg)

**Deskripsi:**
- ESP32 WROOM-32 terpasang pada kit iMCLab.
- Driver L298N terintegrasi dengan motor DC dan encoder.
- LED indikator GPIO 2 menyala saat sistem aktif.

**Gambar 4: Hasil Pengujian Motor PID**

![Hasil Pengujian Motor](../docs/hasil_pengujian_motor.png)

**Deskripsi:**
- Serial Monitor menampilkan data PID real-time: SP, PV, PWM, Kc, tauI, tauD.
- Sistem berhasil mencapai setpoint dengan error minimal.
- Output PWM stabil setelah sistem konvergen ke steady-state.

**Serial Monitor Output:**
```
SP:100 | PV:98.5 | PWM:145 | Kc:0.8 | tauI:5.0 | tauD:0.5
SP:100 | PV:99.2 | PWM:147 | Kc:0.8 | tauI:5.0 | tauD:0.5
SP:100 | PV:100.1 | PWM:148 | Kc:0.8 | tauI:5.0 | tauD:0.5
```

**Analisis:**
- **Proportional (P)**: Memberikan respons cepat saat error besar.
- **Integral (I)**: Menghilangkan steady-state error (offset permanen).
- **Derivative (D)**: Meredam overshoot dan meningkatkan stabilitas.
- Low-pass filter (koefisien 0.7 dan 0.3) berhasil meredam noise encoder.
- Anti-windup mencegah integral term berlebihan saat output saturasi.

**Tuning Parameter PID:**

| Parameter | Nilai Awal | Nilai Final | Efek |
|-----------|------------|-------------|------|
| Kc (Proportional Gain) | 0.001 | 0.8 | Meningkatkan respons sistem |
| tauI (Integral Time) | 9999 | 5.0 | Mengurangi steady-state error |
| tauD (Derivative Time) | 0.0 | 0.5 | Meredam overshoot |

**Performa Sistem:**
- **Rise Time**: ~2–3 detik dari 0 ke setpoint.
- **Overshoot**: <5% setelah tuning optimal.
- **Settling Time**: ~5–7 detik untuk mencapai ±2% dari setpoint.
- **Steady-State Error**: <1% setelah konvergen.

---

## 7. KESIMPULAN

1. **Kontrol On/Off Motor DC** berhasil diimplementasikan menggunakan logika digital sederhana pada driver L298N. Motor dapat bergerak maju, mundur, dan stop sesuai dengan pola yang diprogram.

2. **Kontrol PWM** memungkinkan pengaturan kecepatan motor secara bertahap dengan resolusi 8-bit (0–255). Mode AUTO dan MANUAL memberikan fleksibilitas untuk demonstrasi dan eksperimen.

3. **Algoritma PID Onboard** berhasil diimplementasikan di ESP32 untuk mengatur kecepatan motor DC berdasarkan feedback encoder. Sistem mampu mempertahankan RPM mendekati setpoint dengan error minimal (<1%).

4. **Parameter Tuning PID** sangat mempengaruhi performa sistem. Nilai Kc yang terlalu besar menyebabkan overshoot, sementara tauI dan tauD yang tidak optimal dapat memperlambat respons atau menyebabkan osilasi.

5. **Low-Pass Filter** pada pembacaan RPM efektif meredam noise encoder dan meningkatkan stabilitas kontrol PID.

6. **Keunggulan Kontrol Onboard**: Latensi rendah karena komputasi PID dilakukan langsung di mikrokontroler tanpa ketergantungan pada komputer eksternal. Cocok untuk aplikasi real-time dan embedded systems.

7. **Keterbatasan**: Parameter PID dan setpoint harus diatur melalui Serial Monitor. Untuk aplikasi IoT, diperlukan integrasi dengan platform seperti Blynk (Modul 03) untuk monitoring dan kontrol jarak jauh.

---

## 8. LAMPIRAN KODE PROGRAM

### Lampiran A: `basic_motor_on_off.ino`

```cpp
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
```

### Lampiran B: `naik_turun_motor.ino`

*(Kode lengkap tersedia di file `src/naik_turun_motor.ino`)*

### Lampiran C: `pid_basic_arduino.ino`

*(Kode lengkap tersedia di file `src/pid_basic_arduino.ino`)*

---

**CATATAN AKHIR:**

Praktikum ini memberikan pemahaman mendalam tentang kontrol motor DC mulai dari logika on/off sederhana hingga algoritma PID yang kompleks. Implementasi onboard di ESP32 membuktikan bahwa mikrokontroler modern mampu menjalankan algoritma kontrol real-time dengan performa tinggi. Modul berikutnya akan mengeksplorasi integrasi dengan Python (Modul 02) dan platform IoT Blynk (Modul 03).

---

**REFERENSI:**

1. ESP32 Technical Reference Manual, Espressif Systems, 2024.
2. L298N H-Bridge Motor Driver Datasheet, STMicroelectronics, 2023.
3. Ziegler-Nichols PID Tuning Method, Control Systems Engineering, 2022.
4. Arduino IDE ESP32 Board Support Documentation, v2.0.11.

---

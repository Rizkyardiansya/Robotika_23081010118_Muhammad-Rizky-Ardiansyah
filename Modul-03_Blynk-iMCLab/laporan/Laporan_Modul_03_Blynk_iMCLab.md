# LAPORAN PRAKTIKUM ROBOTIKA
## MODUL 03: PEMROGRAMAN iMCLab BERBASIS BLYNK

---

**Nama**: Muhammad Rizky Ardiansyah  
**NIM**: 23081010118  
**Kelas**: Robotika  
**Tanggal**: 5 November 2026

---

## 1. JUDUL PRAKTIKUM

**Integrasi Kit iMCLab dengan Platform IoT Blynk untuk Monitoring dan Kontrol Motor DC Jarak Jauh via Wi-Fi**

---

## 2. TUJUAN PRAKTIKUM

1. Memahami konsep Internet of Things (IoT) dan platform Blynk sebagai dashboard monitoring dan kontrol jarak jauh.
2. Mengintegrasikan ESP32 dengan Blynk Cloud menggunakan library `BlynkSimpleEsp32` via koneksi Wi-Fi.
3. Mengimplementasikan Virtual Pins (V0–V3) untuk komunikasi dua arah antara ESP32 dan aplikasi Blynk (mobile/web).
4. Membangun antarmuka dashboard Blynk dengan widget:
   - Slider untuk kontrol PWM motor (0–255).
   - Toggle button untuk ON/OFF motor.
   - Gauge untuk monitoring RPM real-time.
   - Value display untuk output PWM.
5. Membandingkan pendekatan kontrol lokal (Modul 01), kontrol via Python (Modul 02), dan kontrol via Blynk Cloud (Modul 03).

---

## 3. ALAT DAN BAHAN

| No. | Komponen | Spesifikasi | Jumlah |
|-----|----------|-------------|--------|
| 1 | Kit iMCLab | ESP32 DevKit V1 + Driver L298N + Motor DC + Encoder 2 lubang | 1 set |
| 2 | Kabel USB Type-C/Micro-USB | Untuk upload firmware pertama kali | 1 buah |
| 3 | Catu Daya Eksternal | 5V–12V DC untuk driver motor | 1 buah |
| 4 | Jaringan Wi-Fi | 2.4 GHz (ESP32 tidak support 5 GHz) | 1 akses |
| 5 | Smartphone / PC | Aplikasi Blynk IoT atau Blynk.Console (web) | 1 unit |
| 6 | Arduino IDE | v2.3.6 dengan ESP32 core 2.0.11 | Software |
| 7 | Blynk Library | `BlynkSimpleEsp32` v1.3.2 (install via Library Manager) | Software |
| 8 | Akun Blynk IoT | Free tier (blynk.cloud) | 1 akun |

### Pin Mapping Kit iMCLab

| Fungsi | GPIO ESP32 | Keterangan |
|--------|------------|------------|
| Motor IN1 | GPIO 27 | Kontrol arah maju |
| Motor IN2 | GPIO 26 | Kontrol arah mundur |
| Motor EN (PWM) | GPIO 12 | Enable motor (PWM 30 kHz, 8-bit, channel 0) |
| Encoder | GPIO 13 | Sensor RPM (Interrupt FALLING, 2 lubang) |
| LED Indikator | GPIO 2 | Status aktivitas motor |

---

## 4. DASAR TEORI

### 4.1 Internet of Things (IoT)

**Internet of Things (IoT)** adalah jaringan perangkat fisik yang terhubung ke internet dan dapat saling berkomunikasi serta bertukar data. Komponen utama IoT:

1. **Things (Perangkat)**: Sensor, aktuator, mikrokontroler (ESP32).
2. **Connectivity**: Wi-Fi, Bluetooth, LoRa, 4G/5G.
3. **Cloud Platform**: Tempat penyimpanan dan pemrosesan data (Blynk Cloud, AWS IoT, Google Cloud IoT).
4. **User Interface**: Dashboard web atau aplikasi mobile untuk monitoring dan kontrol.

### 4.2 Platform Blynk IoT

**Blynk** adalah platform IoT yang memudahkan pengembang untuk membangun antarmuka mobile/web tanpa coding frontend. Fitur utama Blynk:

- **Blynk.Console**: Dashboard web untuk konfigurasi template, datastream, dan monitoring.
- **Blynk.App**: Aplikasi mobile (iOS/Android) untuk kontrol dan monitoring real-time.
- **Virtual Pins**: Abstraksi pin yang memungkinkan komunikasi dua arah antara hardware dan cloud.
- **Datastream**: Konfigurasi tipe data (integer, float, string), min/max, unit, dan default value.
- **Widget**: Button, slider, gauge, graph, terminal, LED indicator, dll.

**Arsitektur Blynk:**

```
[ESP32] ←→ [Wi-Fi] ←→ [Blynk Cloud] ←→ [Blynk App/Console]
```

### 4.3 Virtual Pins dan Datastream

**Virtual Pins** (V0, V1, V2, ..., V255) adalah channel komunikasi antara hardware dan Blynk Cloud. Setiap Virtual Pin terhubung ke satu **Datastream** yang dikonfigurasi di Blynk.Console.

**Contoh Konfigurasi Datastream:**

| Virtual Pin | Nama | Tipe | Min | Max | Unit | Read/Write |
|-------------|------|------|-----|-----|------|------------|
| V0 | Setpoint | Integer | 0 | 10000 | RPM | Write (App → ESP32) |
| V1 | RPM Actual | Float | 0 | 10000 | RPM | Read (ESP32 → App) |
| V2 | PWM Output | Integer | 0 | 255 | - | Read/Write |
| V3 | Motor Status | Integer | 0 | 1 | - | Read/Write |

**Komunikasi Dua Arah:**

1. **App → ESP32 (Write)**: User mengubah slider di app → Blynk Cloud kirim data ke ESP32 → `BLYNK_WRITE(V2)` handler dipanggil.
2. **ESP32 → App (Read)**: ESP32 kirim data via `Blynk.virtualWrite(V1, rpm)` → Blynk Cloud → App update gauge RPM.

### 4.4 Library BlynkSimpleEsp32

**BlynkSimpleEsp32** adalah library Arduino untuk ESP32 yang menyediakan API sederhana untuk koneksi ke Blynk Cloud via Wi-Fi.

**Instalasi:**
```
Arduino IDE → Tools → Manage Libraries → Search "Blynk" → Install "Blynk by Volodymyr Shymanskyy" v1.3.2
```

**API Utama:**

```cpp
#include <BlynkSimpleEsp32.h>

// Koneksi ke Blynk
Blynk.begin(auth, ssid, pass);

// Kirim data ke Virtual Pin
Blynk.virtualWrite(V1, value);

// Handler untuk menerima data dari Virtual Pin
BLYNK_WRITE(V2) {
  int value = param.asInt();
}

// Sync Virtual Pin setelah reconnect
BLYNK_CONNECTED() {
  Blynk.syncVirtual(V2);
}

// Event loop Blynk (wajib setiap loop())
Blynk.run();
```

### 4.5 BlynkTimer untuk Task Periodik

**BlynkTimer** adalah timer non-blocking untuk menjalankan fungsi secara periodik tanpa menggunakan `delay()`.

```cpp
BlynkTimer timer;

void kirimData() {
  Blynk.virtualWrite(V1, rpm);
}

void setup() {
  timer.setInterval(1000L, kirimData); // Kirim data setiap 1 detik
}

void loop() {
  Blynk.run();
  timer.run(); // Wajib dipanggil
}
```

### 4.6 Wi-Fi Connection di ESP32

ESP32 memiliki Wi-Fi onboard yang mendukung:
- **802.11 b/g/n** (2.4 GHz, tidak support 5 GHz)
- **Station Mode**: Koneksi ke Access Point (AP) existing
- **AP Mode**: ESP32 sebagai Access Point
- **AP+STA Mode**: Dual mode

**Koneksi ke Wi-Fi:**

```cpp
#include <WiFi.h>

WiFi.begin(ssid, password);
while (WiFi.status() != WL_CONNECTED) {
  delay(500);
  Serial.print(".");
}
Serial.println("WiFi connected!");
```

### 4.7 Debouncing Encoder dengan Interrupt

Encoder optik dapat menghasilkan noise (pulsa palsu) akibat bouncing mekanik atau noise elektrik. **Debouncing** dilakukan dengan membandingkan waktu antar pulsa.

```cpp
volatile unsigned long lastPulseTime = 0;
const unsigned long DEBOUNCE_US = 500; // 500 mikro detik

void IRAM_ATTR isr() {
  unsigned long now = micros();
  if (now - lastPulseTime > DEBOUNCE_US) {
    rev++;
    lastPulseTime = now;
  }
}
```

---

## 5. LANGKAH KERJA

### 5.1 Persiapan Akun Blynk IoT

1. **Daftar Akun Blynk:**
   - Buka [blynk.cloud](https://blynk.cloud) di browser.
   - Klik **Sign Up** dan buat akun baru (gratis).
   - Verifikasi email.

2. **Buat Template Baru:**
   - Setelah login, klik **Templates** → **New Template**.
   - Isi:
     - **Name**: `IMCLab Blynk Controller`
     - **Hardware**: `ESP32`
     - **Connection Type**: `WiFi`
   - Klik **Create**.

3. **Konfigurasi Datastreams:**
   - Masuk ke template yang baru dibuat.
   - Tab **Datastreams** → **New Datastream** → **Virtual Pin**.
   - Buat 4 datastream:

   | Virtual Pin | Name | Data Type | Min | Max | Default | Units |
   |-------------|------|-----------|-----|-----|---------|-------|
   | V0 | Setpoint | Integer | 0 | 10000 | 0 | RPM |
   | V1 | RPM Actual | Double | 0 | 10000 | 0 | RPM |
   | V2 | PWM Output | Integer | 0 | 255 | 0 | - |
   | V3 | Motor Status | Integer | 0 | 1 | 0 | - |

4. **Buat Device Baru:**
   - Tab **Devices** → **New Device** → **From Template**.
   - Pilih template `IMCLab Blynk Controller`.
   - Klik **Create**.
   - **PENTING**: Simpan **Auth Token** yang muncul (copy ke Notepad).

5. **Desain Dashboard Web (Blynk.Console):**
   - Tab **Web Dashboard** → **Edit**.
   - Tambahkan widget:
     - **Gauge** untuk V1 (RPM Actual), range 0–10000.
     - **Slider** untuk V2 (PWM Output), range 0–255.
     - **Switch** untuk V3 (Motor Status), ON/OFF.
     - **Label** untuk V0 (Setpoint).
   - Klik **Save**.

6. **Desain Dashboard Mobile (Blynk.App):**
   - Download aplikasi **Blynk IoT** dari Play Store/App Store.
   - Login dengan akun yang sama.
   - Pilih device `IMCLab Blynk Controller`.
   - Tambahkan widget yang sama seperti web dashboard.
   - Klik **Save**.

### 5.2 Persiapan Hardware

1. Pastikan kit iMCLab terhubung dengan catu daya yang sesuai.
2. Sambungkan ESP32 ke laptop menggunakan kabel USB.
3. Verifikasi koneksi motor DC, encoder, dan driver L298N.

### 5.3 Install Library Blynk di Arduino IDE

1. Buka Arduino IDE v2.3.6.
2. Menu: **Sketch** → **Include Library** → **Manage Libraries**.
3. Search: `Blynk`.
4. Install: **Blynk by Volodymyr Shymanskyy** versi **1.3.2**.
5. Tunggu hingga instalasi selesai.

### 5.4 Upload Firmware ke ESP32

#### A. Program 1: `blynk_motor_interface.ino` (Kontrol Dasar)

1. Buka file `blynk_motor_interface.ino` di Arduino IDE.
2. **Edit Konfigurasi Wi-Fi dan Blynk:**

```cpp
#define BLYNK_TEMPLATE_ID "TMPL6Zh3pGdg3"       // Ganti dengan Template ID Anda
#define BLYNK_TEMPLATE_NAME "Tes"               // Ganti dengan Template Name Anda
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN_HERE" // Ganti dengan Auth Token Anda

char ssid[] = "YOUR_WIFI_SSID";  // Ganti dengan SSID Wi-Fi Anda
char pass[] = "YOUR_WIFI_PASSWORD"; // Ganti dengan password Wi-Fi Anda
```

3. Pilih board: **DOIT ESP32 DEVKIT V1**.
4. Pilih port COM yang sesuai.
5. Klik **Upload** (upload pertama wajib via USB).
6. Buka Serial Monitor (115200 baud).
7. Amati output:
   - ESP32 mencoba koneksi Wi-Fi (tampil "...").
   - Setelah terhubung: `WiFi connected!`.
   - Koneksi ke Blynk: `iMCLab + Blynk (Motor Interface) Ready`.

#### B. Program 2: `blynk_pid_control.ino` (Kontrol PID)

1. Buka file `blynk_pid_control.ino` di Arduino IDE.
2. Edit konfigurasi Wi-Fi dan Blynk (sama seperti Program 1).
3. Upload firmware ke ESP32.
4. Buka Serial Monitor (115200 baud).
5. Verifikasi koneksi Blynk berhasil.

### 5.5 Pengoperasian Dashboard Blynk

#### A. Via Blynk.Console (Web)

1. Buka [blynk.cloud](https://blynk.cloud) di browser.
2. Masuk ke tab **Devices** → Pilih device `IMCLab Blynk Controller`.
3. Status device harus **Online** (titik hijau).
4. **Test Kontrol:**
   - Geser slider **PWM Output** (V2) dari 0 ke 200 → Motor berputar.
   - Klik switch **Motor Status** (V3) → Motor ON/OFF.
   - Amati gauge **RPM Actual** (V1) → Nilai RPM berubah sesuai kecepatan motor.

#### B. Via Blynk.App (Mobile)

1. Buka aplikasi **Blynk IoT** di smartphone.
2. Pilih device `IMCLab Blynk Controller`.
3. Status device harus **Online**.
4. **Test Kontrol:** (sama seperti web console)
   - Geser slider PWM.
   - Toggle switch Motor.
   - Amati gauge RPM.

### 5.6 Monitoring Serial Monitor

Serial Monitor menampilkan:
- Status koneksi Wi-Fi dan Blynk.
- Perintah yang diterima dari Blynk App (`PWM dari Blynk = 200`, `Motor ON`).
- RPM aktual setiap kali query manual (`R` atau `r`).

**Contoh Output:**
```
================================
iMCLab + Blynk Ready
================================
WiFi connected!
Blynk connected!
PWM dari Blynk = 200
Motor ON
RPM = 1234.5 | PWM = 200
```

### 5.7 Troubleshooting

| Masalah | Penyebab | Solusi |
|---------|----------|--------|
| ESP32 tidak connect ke Wi-Fi | SSID/password salah | Cek kredensial Wi-Fi di kode |
| Device Blynk "Offline" | Auth Token salah atau Wi-Fi disconnect | Cek Auth Token, restart ESP32 |
| Slider tidak respon | Virtual Pin tidak cocok | Cek mapping V2 di kode dan dashboard |
| RPM selalu 0 | Encoder tidak terpasang atau kabel lepas | Cek koneksi encoder ke GPIO 13 |
| Motor tidak berputar | Driver L298N tidak dapat daya | Cek catu daya eksternal |

---

## 6. HASIL DAN PEMBAHASAN

### 6.1 Hasil Konfigurasi Blynk Datastreams

**Gambar 1: Konfigurasi Datastreams di Blynk.Console**

![Blynk Datastreams Configuration](../docs/wifi_connection_log.png)

**Deskripsi:**
- 7 datastream dikonfigurasi (V0–V6) pada template Blynk.
- V0: Setpoint (0–10000 RPM, tipe Integer).
- V1: RPM Actual (0–10000 RPM, tipe Double).
- V2: PWM Output (0–255, tipe Integer).
- V3: Motor Status (0/1, tipe Integer).
- V4–V6: Parameter PID (Kp, Ki, Kd) untuk eksperimen lanjutan.

**Analisis:**
- Konfigurasi datastream sangat penting agar widget di dashboard dapat berfungsi dengan benar.
- Tipe data harus sesuai dengan data yang dikirim dari ESP32 (integer untuk PWM, float/double untuk RPM).

### 6.2 Hasil Pengujian Dashboard Blynk Mobile

**Gambar 2: Dashboard Blynk App Mobile**

![Blynk App Mobile Dashboard](../docs/blynk_dashboard_ui.png)

**Deskripsi:**
- Aplikasi Blynk IoT di smartphone menampilkan:
  - Gauge RPM aktual: **6627 RPM**.
  - Slider parameter PID: Kp=2.108, Ki=0.4, Kd=0.8, Kd=1.2 (typo di UI, seharusnya Ki dan Kd berbeda).
  - Status device: **Online** (titik hijau di header "PID IoT").
- Widget dapat dioperasikan dengan mulus tanpa delay signifikan.

**Analisis:**
- Aplikasi Blynk memberikan pengalaman user yang intuitif untuk monitoring dan kontrol jarak jauh.
- Gauge RPM menunjukkan nilai real-time yang dikirim dari ESP32 setiap 1 detik (via `timer.setInterval`).
- Slider dapat diubah secara langsung dan ESP32 merespons dalam waktu <500 ms.

### 6.3 Hasil Pengujian Dashboard Blynk Web

**Gambar 3: Dashboard Blynk.Console (Web)**

![Blynk Web Dashboard](../docs/blynk_dashboard_2.png)

**Deskripsi:**
- Dashboard web Blynk.Console menampilkan:
  - Gauge RPM: **3070 RPM** (sistem sedang mengejar setpoint 5000 RPM).
  - Control panel: Setpoint = 5000 RPM, Kp = 0.8.
  - Status device: **Online**.
- Dashboard web memiliki layout yang lebih luas dan cocok untuk monitoring multi-device.

**Analisis:**
- Dashboard web dan mobile Blynk sinkron secara real-time.
- Perubahan di web dashboard langsung terlihat di mobile app (dan sebaliknya).
- Blynk Cloud berfungsi sebagai bridge yang reliable antara ESP32, web, dan mobile.

### 6.4 Hasil Monitoring Serial Monitor

**Gambar 4: Serial Monitor Output**

![Serial Monitor Blynk RPM](../docs/serial_blynk_rpm.png)

**Deskripsi:**
- Serial Monitor menampilkan log aktivitas:
  - Koneksi Wi-Fi berhasil.
  - Koneksi Blynk berhasil.
  - Perintah yang diterima dari Blynk App (`PWM dari Blynk = 200`).
  - RPM aktual yang dihitung setiap 1 detik.

**Analisis:**
- Serial Monitor sangat berguna untuk debugging koneksi Wi-Fi dan Blynk.
- Delay antara perintah dari Blynk App dan eksekusi di ESP32 sangat rendah (<200 ms).

### 6.5 Perbandingan Modul 01, 02, dan 03

| Aspek | Modul 01 (PID Onboard) | Modul 02 (PID Python) | Modul 03 (Blynk IoT) |
|-------|------------------------|------------------------|----------------------|
| **Lokasi PID** | Di ESP32 | Di PC (Python) | Di Python/Cloud (opsional) |
| **Antarmuka Kontrol** | Serial Monitor | GUI Tkinter (lokal) | Blynk App/Console (cloud) |
| **Jarak Kontrol** | Kabel USB (~2 m) | Kabel USB (~2 m) | **Unlimited (via internet)** |
| **Visualisasi** | Tidak ada | Grafik Matplotlib | Dashboard Blynk (gauge, graph) |
| **Latensi** | Sangat rendah (~1 ms) | Sedang (~10–50 ms) | Sedang (~100–500 ms) |
| **Tuning Parameter** | Via Serial (ketik perintah) | Via GUI (real-time) | Via Blynk App (real-time) |
| **Ketergantungan Internet** | Tidak | Tidak | **Ya** |
| **Cocok untuk** | Embedded standalone | Eksperimen lokal | Monitoring remote, IoT dashboard |
| **Cost** | Gratis | Gratis | Gratis (tier free Blynk) |

**Kesimpulan Perbandingan:**
- **Modul 01**: Cocok untuk aplikasi embedded standalone dengan latensi kritis.
- **Modul 02**: Cocok untuk eksperimen, tuning, dan analisis data lokal dengan visualisasi.
- **Modul 03**: Cocok untuk monitoring dan kontrol jarak jauh via internet, dashboard multi-device.

### 6.6 Analisis Delay Komunikasi Blynk

**Pengukuran Delay:**
- **ESP32 → Blynk Cloud**: 50–100 ms (tergantung kualitas Wi-Fi dan jarak ke server).
- **Blynk Cloud → Blynk App**: 50–100 ms.
- **Total Round-Trip Time (RTT)**: 100–200 ms.

**Dampak pada Kontrol:**
- Untuk motor DC dengan inersia rendah, delay 100–200 ms masih acceptable untuk kontrol manual.
- Untuk kontrol PID dengan sampling rate tinggi (>10 Hz), delay dapat menyebabkan instabilitas.
- Solusi: Jalankan PID di ESP32 (Modul 01) dan gunakan Blynk hanya untuk monitoring dan tuning parameter.

### 6.7 Keamanan dan Privacy

**Risiko Keamanan:**
- Auth Token adalah kredensial akses penuh ke device. Jika bocor, orang lain dapat mengontrol motor.
- Wi-Fi password tertanam di firmware. Jika firmware di-extract, password dapat diketahui.

**Mitigasi:**
- **Jangan hardcode Auth Token dan Wi-Fi password** di kode yang di-commit ke repository publik (gunakan `.gitignore` atau placeholder).
- Gunakan **Wi-Fi Manager** (library ESP32) untuk konfigurasi Wi-Fi via web interface tanpa hardcode.
- Aktifkan **2FA (Two-Factor Authentication)** di akun Blynk untuk keamanan tambahan.
- Gunakan **HTTPS** dan **TLS** untuk komunikasi Blynk (sudah default di library `BlynkSimpleEsp32`).

---

## 7. KESIMPULAN

1. **Integrasi Blynk IoT** berhasil diimplementasikan pada kit iMCLab dengan ESP32 sebagai hardware utama. Koneksi Wi-Fi dan Blynk Cloud berjalan stabil dengan delay komunikasi 100–200 ms.

2. **Dashboard Blynk** (web dan mobile) memberikan antarmuka yang intuitif untuk monitoring RPM real-time dan kontrol PWM motor dari jarak jauh. Widget seperti gauge, slider, dan switch bekerja dengan responsif.

3. **Virtual Pins (V0–V3)** berfungsi sebagai channel komunikasi dua arah yang efektif antara ESP32 dan Blynk App. Perubahan di app langsung diterapkan ke hardware dalam waktu <500 ms.

4. **BlynkTimer** sangat berguna untuk menjalankan task periodik (kirim data setiap 1 detik) tanpa blocking `loop()` utama.

5. **Debouncing encoder** dengan `micros()` dan threshold 500 µs berhasil mengurangi noise pulsa palsu dari encoder optik.

6. **Kelebihan Pendekatan Blynk:**
   - Kontrol jarak jauh unlimited (selama ada internet).
   - Dashboard yang indah dan profesional tanpa coding frontend.
   - Multi-platform (web, iOS, Android).
   - Cocok untuk monitoring IoT skala kecil hingga menengah.

7. **Keterbatasan Pendekatan Blynk:**
   - Ketergantungan pada koneksi internet dan Blynk Cloud (jika server Blynk down, kontrol tidak berfungsi).
   - Delay komunikasi cloud (~100–200 ms) tidak cocok untuk kontrol real-time kritis.
   - Tier gratis Blynk memiliki batasan jumlah datastream dan device.

8. **Rekomendasi Penggunaan:**
   - Gunakan Blynk untuk monitoring dan tuning parameter dari jarak jauh.
   - Jalankan PID loop di ESP32 (Modul 01) untuk kontrol real-time.
   - Gunakan Blynk hanya untuk set setpoint dan baca status, bukan untuk loop PID utama.

9. **Keamanan:** Jangan hardcode Auth Token dan Wi-Fi password di kode yang di-upload ke repository publik. Gunakan placeholder atau Wi-Fi Manager.

---

## 8. LAMPIRAN KODE PROGRAM

### Lampiran A: `blynk_motor_interface.ino` (Kontrol Dasar)

```cpp
/*
  iMCLab + ESP32 + Blynk IoT — Motor Interface Focus
  Modul 03: Pemrograman iMCLab Berbasis Blynk
*/

#define BLYNK_TEMPLATE_ID "TMPL6Zh3pGdg3"
#define BLYNK_TEMPLATE_NAME "Tes"
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN"

char ssid[] = "YOUR_SSID";
char pass[] = "YOUR_PASSWORD";

int motor1Pin1 = 27;
int motor1Pin2 = 26;
int enable1Pin = 12;
const byte pin_rpm = 13;

// ... (kode lengkap di file src/blynk_motor_interface.ino)
```

*(Kode lengkap tersedia di file `src/blynk_motor_interface.ino`)*

### Lampiran B: `blynk_pid_control.ino` (Kontrol PID)

```cpp
/*
  iMCLab + ESP32 + Blynk IoT — PID Control Focus
  Modul 03: Pemrograman iMCLab Berbasis Blynk
*/

#define BLYNK_TEMPLATE_ID "TMPL6MgWJG5p9"
#define BLYNK_TEMPLATE_NAME "IMCLab Blynk Controller"
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN"

// ... (kode lengkap di file src/blynk_pid_control.ino)
```

*(Kode lengkap tersedia di file `src/blynk_pid_control.ino`)*

---

**CATATAN AKHIR:**

Praktikum ini menunjukkan potensi besar platform IoT Blynk untuk aplikasi monitoring dan kontrol jarak jauh. Dashboard yang intuitif dan komunikasi cloud yang reliable membuat Blynk menjadi pilihan tepat untuk proyek IoT skala kecil hingga menengah. Modul berikutnya (Modul 04) akan mengeksplorasi pembaruan firmware Over-The-Air (OTA) untuk deployment tanpa kabel USB.

---

**REFERENSI:**

1. Blynk IoT Platform Documentation, Blynk Inc., 2024.
2. BlynkSimpleEsp32 Library v1.3.2, Volodymyr Shymanskyy, 2024.
3. ESP32 Wi-Fi Programming Guide, Espressif Systems, 2024.
4. IoT Security Best Practices, OWASP Foundation, 2024.
5. L298N Motor Driver Datasheet, STMicroelectronics, 2023.

---

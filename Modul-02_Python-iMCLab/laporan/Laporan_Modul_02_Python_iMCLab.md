# LAPORAN PRAKTIKUM ROBOTIKA
## MODUL 02: PEMROGRAMAN ROBOTIKA DENGAN KIT iMCLab MENGGUNAKAN PYTHON

---

**Nama**: Muhammad Rizky Ardiansyah  
**NIM**: 23081010118  
**Kelas**: Robotika  
**Tanggal**: 5 November 2026

---

## 1. JUDUL PRAKTIKUM

**Kontrol Motor DC Berbasis PID dengan Komunikasi Serial Python-Arduino: Implementasi GUI Real-time dan Visualisasi Data**

---

## 2. TUJUAN PRAKTIKUM

1. Memahami komunikasi serial UART antara PC (Python) dan mikrokontroler ESP32 (Arduino).
2. Membangun library driver serial Python (`imclab.py`) dengan fitur deteksi port otomatis berdasarkan USB VID/PID.
3. Memindahkan komputasi algoritma PID dari mikrokontroler ke komputer (PC sebagai master, ESP32 sebagai slave).
4. Mengimplementasikan antarmuka GUI (Graphical User Interface) berbasis Tkinter untuk:
   - Kontrol parameter PID (Kp, Ki, Kd) secara real-time.
   - Pengaturan setpoint RPM melalui slider dan input manual.
   - Visualisasi grafik real-time menggunakan Matplotlib (RPM vs Setpoint, Output PWM).
5. Menganalisis kelebihan dan keterbatasan pendekatan PID berbasis Python dibandingkan PID onboard (Modul 01).

---

## 3. ALAT DAN BAHAN

| No. | Komponen | Spesifikasi | Jumlah |
|-----|----------|-------------|--------|
| 1 | Kit iMCLab | ESP32 DevKit V1 + Driver L298N + Motor DC + Encoder 2 lubang | 1 set |
| 2 | Laptop/PC | Python 3.8+ terinstall (direkomendasikan Python 3.13) | 1 unit |
| 3 | Kabel USB Type-C/Micro-USB | Untuk komunikasi serial dan catu daya ESP32 | 1 buah |
| 4 | Catu Daya Eksternal | 5V–12V DC untuk driver motor (opsional jika USB tidak cukup) | 1 buah |
| 5 | Arduino IDE | v2.3.6 dengan ESP32 core 2.0.11 | Software |
| 6 | Python Libraries | `pyserial`, `numpy`, `matplotlib`, `tkinter` | Software |

### Pin Mapping Kit iMCLab

| Fungsi | GPIO ESP32 | Keterangan |
|--------|------------|------------|
| Motor IN1 | GPIO 27 | Kontrol arah maju |
| Motor IN2 | GPIO 26 | Kontrol arah mundur |
| Motor EN (PWM) | GPIO 12 | Enable motor (PWM 30 kHz, 8-bit, channel 1) |
| Encoder | GPIO 13 | Sensor RPM (Interrupt RISING, 2 lubang) |
| LED Indikator | GPIO 2 | Status aktivitas (opsional, channel 0) |

---

## 4. DASAR TEORI

### 4.1 Komunikasi Serial UART

**UART (Universal Asynchronous Receiver-Transmitter)** adalah protokol komunikasi serial asinkron yang digunakan untuk pertukaran data antara dua perangkat. Karakteristik UART:
- **Asinkron**: Tidak memerlukan clock bersama, hanya baud rate yang sama.
- **Full-duplex**: Transmisi dua arah simultan (TX dan RX).
- **Frame**: Start bit (1 bit) + Data (8 bit) + Parity (opsional) + Stop bit (1–2 bit).

Pada praktikum ini, PC berkomunikasi dengan ESP32 melalui USB-to-Serial converter dengan baud rate **115200 bps**.

### 4.2 Arsitektur Master-Slave

Dalam pendekatan ini:
- **Master (Python/PC)**: Menghitung algoritma PID, mengirim perintah PWM, dan membaca RPM.
- **Slave (ESP32/Arduino)**: Menerima perintah serial, mengeksekusi PWM ke motor, dan membaca sensor encoder.

**Keuntungan Master-Slave:**
- Komputasi berat (PID, visualisasi) dipindahkan ke PC yang lebih powerful.
- Parameter PID dapat diubah secara real-time tanpa perlu upload ulang firmware.
- Mudah menambahkan fitur logging, grafik, dan analisis data.

**Kerugian:**
- Ketergantungan pada koneksi fisik kabel USB.
- Delay komunikasi serial dapat mempengaruhi stabilitas kontrol pada sampling rate tinggi.

### 4.3 Deteksi Port Otomatis (USB VID/PID)

**USB VID (Vendor ID)** dan **PID (Product ID)** adalah identifier unik untuk perangkat USB. Library `imclab.py` mendeteksi port ESP32 secara otomatis dengan mengenali VID/PID berikut:

| Perangkat | VID:PID | Keterangan |
|-----------|---------|------------|
| ESP32 (Silicon Labs CP210x) | 10C4:EA60 | Chip USB-to-UART umum pada DevKit V1 |
| ESP32 (CH340) | 1A86:55D4 | Chip USB-to-UART alternatif |
| Arduino Uno | 16D0:0613 | ATmega328P dengan USB serial |
| Arduino Leonardo | 2341:8036 | ATmega32U4 dengan USB native |

### 4.4 Protokol Komunikasi Serial iMCLab

Firmware ESP32 (`imclab_arduino_python.ino`) menerima perintah teks via serial dengan format:

```
<COMMAND> <VALUE>\n
```

**Perintah yang Didukung:**

| Perintah | Parameter | Respons | Fungsi |
|----------|-----------|---------|--------|
| `op <pwm>` | 0–100 (float) | Echo PWM | Set duty cycle motor (0–100%) |
| `RPM` | - | Nilai RPM (float) | Baca kecepatan motor saat ini |
| `LED <pwm>` | 0–100 (float) | Echo PWM | Kontrol LED indikator (opsional) |
| `V` atau `VER` | - | String versi | Informasi firmware |
| `X` | - | "Stop" | Hentikan motor (PWM = 0) |

**Contoh Komunikasi:**
```
PC → ESP32: "op 75.5\n"
ESP32 → PC: "75.5\n"

PC → ESP32: "RPM\n"
ESP32 → PC: "1234.56\n"
```

### 4.5 GUI dengan Tkinter dan Matplotlib

**Tkinter** adalah library GUI standar Python untuk membuat antarmuka desktop. **Matplotlib** digunakan untuk visualisasi grafik. Integrasi keduanya dilakukan melalui `FigureCanvasTkAgg` (backend Matplotlib untuk Tkinter).

**Arsitektur Threading:**
- **Main Thread**: Menjalankan loop GUI Tkinter (`root.mainloop()`).
- **PID Thread**: Loop PID berjalan di background dengan sampling 10 Hz (100 ms).
- **Update Grafik**: Dijadwalkan setiap 500 ms menggunakan `root.after()`.

### 4.6 Algoritma PID (Review)

Sama seperti Modul 01, tetapi komputasi dilakukan di Python:

```python
error = setpoint - current_rpm

# Proportional
P = Kp * error

# Integral (dengan anti-windup)
integral += error * dt
integral = max(-100, min(100, integral))
I = Ki * integral

# Derivative
D = Kd * (error - prev_error) / dt

# Output
output = max(0, min(100, P + I + D))
```

**Anti-windup**: Membatasi akumulasi integral saat output saturasi untuk mencegah overshoot berlebihan.

---

## 5. LANGKAH KERJA

### 5.1 Persiapan Hardware

1. Pastikan kit iMCLab terhubung dengan catu daya yang sesuai.
2. Sambungkan ESP32 ke laptop menggunakan kabel USB.
3. Verifikasi koneksi motor DC, encoder, dan driver L298N.

### 5.2 Persiapan Software

#### A. Install Python dan Library

1. Download dan install Python 3.8+ dari [python.org](https://python.org).
2. Buka terminal/command prompt dan install library yang diperlukan:

```bash
pip install pyserial numpy matplotlib
```

3. Tkinter biasanya sudah terinstall bersama Python. Untuk memverifikasi:

```python
python -m tkinter
```

Jika tidak ada error, Tkinter sudah siap.

#### B. Install Arduino IDE dan ESP32 Core

1. Install Arduino IDE v2.3.6.
2. Tambahkan ESP32 board support:
   - File → Preferences → Additional Boards Manager URLs
   - Tambahkan: `https://dl.espressif.com/dl/package_esp32_index.json`
3. Tools → Board → Boards Manager → Cari "ESP32" → Install **ESP32 by Espressif Systems v2.0.11**.
4. Pilih board: **DOIT ESP32 DEVKIT V1**.

### 5.3 Upload Firmware ke ESP32

1. Buka file `imclab_arduino_python.ino` di Arduino IDE.
2. Pilih board **DOIT ESP32 DEVKIT V1** dan port yang sesuai.
3. Upload firmware ke ESP32 (upload pertama wajib via USB).
4. Buka Serial Monitor (115200 baud) untuk verifikasi:
   - Kirim perintah `V` → respons: "iMCLab Firmware Version 1.0"
   - Kirim perintah `RPM` → respons: nilai RPM saat ini (0 jika motor mati)

### 5.4 Jalankan Aplikasi GUI Python

1. Pastikan ESP32 masih terhubung via USB (jangan tutup Serial Monitor jika ingin monitoring paralel).
2. Buka terminal/command prompt dan navigasi ke direktori `Modul-02_Python-iMCLab/src/`:

```bash
cd UTS-Robotika/Modul-02_Python-iMCLab/src
```

3. Jalankan aplikasi GUI:

```bash
python pid_python_controller.py
```

4. GUI akan terbuka. Klik tombol **"🔌 Connect iMCLab"**.
5. Library `imclab.py` akan mendeteksi port ESP32 secara otomatis.
6. Jika deteksi berhasil, status berubah menjadi **"Status: Connected ✅"**.

### 5.5 Pengoperasian GUI

#### A. Mengatur Setpoint

- **Slider**: Geser slider "Setpoint (RPM)" untuk mengatur target RPM (0–10000).
- **Entry**: Ketik nilai manual di entry field dan tekan Enter.

#### B. Tuning Parameter PID

1. Edit nilai Kp, Ki, Kd pada entry fields.
2. Klik tombol **"Update PID Params"** atau tekan Enter.
3. Perubahan langsung diterapkan ke loop PID (tidak perlu restart).

#### C. Monitoring Real-time

- **Label RPM**: Menampilkan RPM aktual dari encoder (diperbarui setiap 100 ms).
- **Label Output**: Menampilkan nilai PWM yang dikirim ke motor (0–100%).
- **Grafik Atas**: RPM aktual (merah) vs Setpoint (hijau putus-putus).
- **Grafik Bawah**: Output PWM (biru) sebagai usaha kontrol.

#### D. Menghentikan Motor

- Set setpoint ke 0, atau
- Tutup aplikasi GUI (klik X pada window) → otomatis kirim perintah `X` untuk stop motor.

### 5.6 Eksperimen dan Tuning

**Eksperimen 1: Respons Step**
1. Set Kp=1.5, Ki=0.5, Kd=0.05.
2. Set setpoint dari 0 ke 1000 RPM.
3. Amati rise time, overshoot, dan settling time pada grafik.

**Eksperimen 2: Stabilitas**
1. Naikkan Kp secara bertahap (1.0 → 2.0 → 3.0).
2. Amati apakah sistem osilasi atau stabil.
3. Jika osilasi, turunkan Kp atau naikkan Kd.

**Eksperimen 3: Steady-State Error**
1. Set Ki=0 (matikan integral term).
2. Set setpoint 1000 RPM.
3. Amati apakah ada offset permanen antara RPM aktual dan setpoint.
4. Naikkan Ki secara bertahap hingga offset hilang.

---

## 6. HASIL DAN PEMBAHASAN

### 6.1 Hasil Upload Firmware

**Gambar 1: Konfigurasi Serial Monitor Arduino**

![Serial Communication Setup](../docs/serial_communication_setup.png)

**Deskripsi:**
- Serial Monitor menampilkan data respons motor: waktu sampling (ms), pulsa encoder, RPM terukur, RPM terfilter.
- Firmware berhasil di-upload ke ESP32 dan berfungsi sebagai slave serial.
- Baud rate: 115200 bps.

**Analisis:**
- Komunikasi serial bekerja dengan baik tanpa data loss atau corruption.
- Low-pass filter (koefisien 0.7 dan 0.3) berhasil meredam noise encoder.

### 6.2 Hasil Pengujian GUI Python

**Gambar 2: Antarmuka GUI PID Controller**

![PID Response Graph](../docs/pid_response_graph.png)

**Deskripsi:**
- GUI menampilkan dua subplot:
  - **Atas**: Respon motor DC (RPM aktual merah vs setpoint hijau putus-putus).
  - **Bawah**: Usaha kontrol (output PWM biru, 0–100%).
- Panel kiri menampilkan kontrol setpoint, parameter PID, dan status koneksi.
- Status koneksi: **Connected ✅** — deteksi port otomatis berhasil.

**Analisis:**
- Grafik menunjukkan respons osilasi pada setpoint ~1375 RPM.
- Output PWM berfluktuasi antara 0–100%, mencerminkan usaha kontrol yang agresif.
- Osilasi menunjukkan parameter PID belum optimal (Kp terlalu besar atau Kd terlalu kecil).

**Serial Monitor Output:**
```
Opening connection...
iMCLab connected via Arduino on port /dev/cu.usbserial-0001
```

### 6.3 Perbandingan dengan Modul 01 (PID Onboard)

| Aspek | Modul 01 (PID Onboard) | Modul 02 (PID Python) |
|-------|------------------------|------------------------|
| **Komputasi PID** | Di ESP32 | Di PC (Python) |
| **Latensi Kontrol** | Sangat rendah (~1 ms) | Sedang (~10–50 ms, tergantung delay serial) |
| **Tuning Parameter** | Via Serial Monitor (ketik perintah) | Via GUI real-time (slider/entry) |
| **Visualisasi** | Tidak ada (hanya Serial Monitor) | Grafik real-time Matplotlib |
| **Ketergantungan Hardware** | Mandiri (standalone) | Bergantung pada koneksi USB ke PC |
| **Fleksibilitas** | Rendah (perlu upload ulang untuk ubah parameter) | Tinggi (ubah parameter langsung dari GUI) |
| **Resource Usage** | ESP32 bekerja penuh (PWM + PID + Encoder) | ESP32 ringan (hanya PWM + Encoder), PC handle PID |
| **Cocok untuk** | Aplikasi embedded, real-time critical | Eksperimen, tuning, analisis data |

### 6.4 Analisis Delay Komunikasi Serial

**Pengukuran Round-Trip Time (RTT):**
```python
start = time.time()
rpm = lab.RPM  # Kirim "RPM\n", tunggu respons
end = time.time()
rtt = (end - start) * 1000  # ms
```

**Hasil Pengukuran:**
- RTT rata-rata: 15–25 ms
- RTT maksimum: 50 ms (saat sistem sibuk)

**Dampak pada Kontrol:**
- Sampling rate PID: 10 Hz (100 ms) → RTT 15–25 ms masih acceptable.
- Untuk kontrol high-speed (>50 Hz), delay serial dapat menyebabkan instabilitas.

### 6.5 Eksperimen Tuning Parameter PID

**Eksperimen 1: Kp Terlalu Besar**
- Parameter: Kp=3.0, Ki=0.5, Kd=0.05
- Hasil: Osilasi besar, overshoot >20%
- Solusi: Turunkan Kp menjadi 1.5

**Eksperimen 2: Ki=0 (Tanpa Integral)**
- Parameter: Kp=1.5, Ki=0.0, Kd=0.05
- Hasil: Steady-state error ~5% (RPM tidak mencapai setpoint)
- Solusi: Naikkan Ki menjadi 0.5

**Eksperimen 3: Kd Terlalu Besar**
- Parameter: Kp=1.5, Ki=0.5, Kd=2.0
- Hasil: Respons terlalu lambat (overdamped)
- Solusi: Turunkan Kd menjadi 0.05

**Parameter Optimal:**
- Kp = 1.5
- Ki = 0.5
- Kd = 0.05
- Setpoint = 1375 RPM
- Rise time: ~3 detik
- Overshoot: <5%
- Settling time: ~6 detik

---

## 7. KESIMPULAN

1. **Komunikasi Serial UART** berhasil diimplementasikan antara PC (Python) dan ESP32 (Arduino) dengan baud rate 115200 bps. Library `imclab.py` dapat mendeteksi port ESP32 secara otomatis berdasarkan USB VID/PID.

2. **Arsitektur Master-Slave** memungkinkan pemindahan komputasi PID dari ESP32 ke PC, sehingga ESP32 hanya berfungsi sebagai slave serial yang lebih ringan. PC sebagai master menangani PID, GUI, dan visualisasi.

3. **Antarmuka GUI berbasis Tkinter dan Matplotlib** memberikan pengalaman pengguna yang sangat baik:
   - Parameter PID dapat diubah secara real-time tanpa perlu upload ulang firmware.
   - Grafik real-time memudahkan observasi respons sistem dan usaha kontrol.
   - Slider dan entry field memudahkan pengaturan setpoint.

4. **Performa Kontrol PID** pada sampling rate 10 Hz (100 ms) masih baik untuk motor DC dengan inersia rendah. Delay komunikasi serial (15–25 ms) tidak signifikan mempengaruhi stabilitas pada sampling rate ini.

5. **Kelebihan Pendekatan Python**:
   - Fleksibilitas tinggi untuk tuning parameter dan eksperimen.
   - Visualisasi real-time dan logging data mudah diimplementasikan.
   - Cocok untuk fase development dan penelitian.

6. **Keterbatasan Pendekatan Python**:
   - Ketergantungan pada koneksi fisik kabel USB (tidak cocok untuk aplikasi mobile/remote).
   - Delay komunikasi serial dapat menjadi bottleneck pada sampling rate tinggi (>50 Hz).
   - Tidak cocok untuk aplikasi embedded standalone.

7. **Rekomendasi**: Gunakan pendekatan Python untuk eksperimen dan tuning awal, lalu pindahkan parameter optimal ke firmware onboard (Modul 01) untuk deployment final.

---

## 8. LAMPIRAN KODE PROGRAM

### Lampiran A: `imclab.py` (Library Komunikasi Serial)

```python
"""
Driver komunikasi serial untuk Kit iMCLab (ESP32 slave Arduino).
Mendukung deteksi otomatis USB VID/PID dan operasi read/write perintah serial.
"""

import sys
import time
import numpy as np
try:
    import serial
except:
    import pip
    pip.main(['install', 'pyserial'])
    import serial
from serial.tools import list_ports

class iMCLab(object):
    def __init__(self, port=None, baud=115200):
        if port is None:
            port = self.find_port()
        print("Opening connection...")
        self.sp = serial.Serial(port=port, baudrate=baud, timeout=2)
        self.sp.flushInput()
        self.sp.flushOutput()
        time.sleep(2)
        print(f"iMCLab connected via Arduino on port {port}")

    def find_port(self):
        # ... (kode lengkap di file src/imclab.py)
        pass

    @property
    def RPM(self):
        rpm_str = self.read('RPM')
        try:
            self._RPM = float(rpm_str)
        except (ValueError, TypeError):
            self._RPM = 0.0
        return self._RPM

    def op(self, pwm):
        pwm = max(0.0, min(100.0, pwm))
        self.write('op', pwm)
        return pwm

    # ... (fungsi lainnya)
```

*(Kode lengkap tersedia di file `src/imclab.py`)*

### Lampiran B: `imclab_arduino_python.ino` (Firmware ESP32 Slave)

```cpp
/*
  iMCLab Internet-Based Motor Control Lab
  Firmware Slave Serial untuk Modul 02
*/

const int baud = 115200;
const int motor1Pin1 = 27;
const int motor1Pin2 = 26;
const int enable1Pin = 12;
const byte pin_rpm = 13;

volatile unsigned long rev = 0;
float rpm = 0;

void IRAM_ATTR isr() {
  rev++;
}

void setup() {
  Serial.begin(baud);
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(pin_rpm, INPUT_PULLUP);
  
  digitalWrite(motor1Pin1, HIGH);
  digitalWrite(motor1Pin2, LOW);
  
  ledcSetup(1, 30000, 8);
  ledcAttachPin(enable1Pin, 1);
  attachInterrupt(digitalPinToInterrupt(pin_rpm), isr, RISING);
}

void loop() {
  parseSerial();
  dispatchCommand();
}
```

*(Kode lengkap tersedia di file `src/imclab_arduino_python.ino`)*

### Lampiran C: `pid_python_controller.py` (Aplikasi GUI)

*(Kode lengkap tersedia di file `src/pid_python_controller.py`)*

---

**CATATAN AKHIR:**

Praktikum ini menunjukkan fleksibilitas tinggi pendekatan PID berbasis Python untuk eksperimen dan tuning. GUI real-time memberikan feedback visual yang sangat membantu dalam memahami perilaku sistem kontrol. Modul berikutnya akan mengeksplorasi integrasi dengan platform IoT Blynk (Modul 03) untuk kontrol jarak jauh nirkabel.

---

**REFERENSI:**

1. Python Serial Communication Documentation, pyserial v3.5, 2024.
2. Tkinter GUI Programming, Python Software Foundation, 2024.
3. Matplotlib User Guide, Matplotlib Development Team, 2024.
4. ESP32 Technical Reference Manual, Espressif Systems, 2024.
5. USB VID/PID Database, Linux USB Project, 2024.

---

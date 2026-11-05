# Repositori Praktikum UTS Robotika

![Robotika](https://img.shields.io/badge/Subject-Robotika-blue.svg)

![Status](https://img.shields.io/badge/UTS-Completed-brightgreen.svg)

![Platform](https://img.shields.io/badge/Platform-Arduino%20%7C%20ESP32%20%7C%20Python%20%7C%20Blynk-orange.svg)

Dokumen ini berisi dokumentasi lengkap, kode program (*source code*), dan laporan praktikum untuk **Tugas Tengah Semester (UTS) Mata Kuliah Robotika**. Seluruh materi disusun secara sistematis ke dalam 4 modul utama berbasis Kit iMCLab.

---

## 📋 Daftar Isi

1. [Ringkasan Proyek](#-ringkasan-proyek)
2. [Struktur Direktori Repositori](#-struktur-direktori-repositori)
3. [Ringkasan Modul Praktikum](#-ringkasan-modul-praktikum)
   - [Modul 01: Basic Robotika iMCLab](#modul-01-pemrograman-basic-robotika-dengan-kit-imclab)
   - [Modul 02: Python Robotika iMCLab](#modul-02-pemrograman-robotika-dengan-kit-imclab-menggunakan-python)
   - [Modul 03: Blynk iMCLab](#modul-03-pemrograman-imclab-berbasis-blynk)
   - [Modul 04: OTA Berbasis Blynk](#modul-04-pemrograman-ota-berbasis-blynk)
4. [Persyaratan Hardware & Software](#-persyaratan-hardware--software)
5. [Panduan Penggunaan](#-panduan-penggunaan)
6. [Struktur Laporan Praktikum](#-struktur-laporan-praktikum)
7. [Referensi & Attribution](#-referensi--attribution)

---

## 🤖 Ringkasan Proyek

Repositori ini dikembangkan sebagai syarat memenuhi kelengkapan Ujian Tengah Semester (UTS) Robotika. Proyek ini mendokumentasikan eksplorasi kendali sistem robotika dasar, integrasi antarmuka Python untuk analisis respon transient (PID), kendali nirkabel berbasis Internet of Things (IoT) menggunakan Blynk, serta mekanisme pembaruan *firmware* tanpa kabel melalui fitur *Over-The-Air* (OTA).

---

## 📁 Struktur Direktori Repositori

```text
UTS-Robotika/
├── README.md
├── Modul-01_Basic-iMCLab/
│   ├── src/
│   │   ├── basic_motor_on_off.ino
│   │   ├── naik_turun_motor.ino
│   │   └── pid_basic_arduino.ino
│   ├── docs/
│   │   ├── skema_rangkain.png
│   │   └── hasil_pengujian_motor.jpg
│   └── laporan/
│       └── Laporan_Modul_01_Basic_iMCLab.md
├── Modul-02_Python-iMCLab/
│   ├── src/
│   │   ├── pid_python_controller.py
│   │   └── experimental_analysis.ipynb
│   ├── docs/
│   │   ├── serial_communication_setup.png
│   │   └── pid_response_graph.png
│   └── laporan/
│       └── Laporan_Modul_02_Python_iMCLab.md
├── Modul-03_Blynk-iMCLab/
│   ├── src/
│   │   ├── blynk_pid_control.ino
│   │   └── blynk_motor_interface.ino
│   ├── docs/
│   │   ├── blynk_dashboard_ui.png
│   │   └── wifi_connection_log.png
│   └── laporan/
│       └── Laporan_Modul_03_Blynk_iMCLab.md
└── Modul-04_OTA-Blynk/
    ├── src/
    │   ├── arduino_ota_blynk.ino
    │   └── basic_ota_led_blink.ino
    ├── docs/
    │   ├── ota_upload_status.png
    │   └── blynk_ota_console.png
    └── laporan/
        └── Laporan_Modul_04_OTA_Blynk.md
```

---

## 🛠 Ringkasan Modul Praktikum

### Modul 01: Pemrograman Basic Robotika dengan Kit iMCLab

- **Fokus**: Pemrograman dasar mikrokontroler, kontrol logika *on/off* motor DC, gerakan mekanik naik-turun, serta implementasi algoritma dasar PID ($K_p, K_i, K_d$) pada Arduino IDE.
- **Komponen Utama**:
  - `basic_motor_on_off.ino`
  - `naik_turun_motor.ino`
  - `pid_basic_arduino.ino`

### Modul 02: Pemrograman Robotika dengan Kit iMCLab Menggunakan Python

- **Fokus**: Komunikasi serial (UART) antara PC dan Kit iMCLab, analisis data sensor/aktuator *real-time*, dan visualisasi kurva respon PID menggunakan Python & Jupyter Notebook.
- **Komponen Utama**:
  - `pid_python_controller.py`
  - `experimental_analysis.ipynb`

### Modul 03: Pemrograman iMCLab Berbasis Blynk

- **Fokus**: Integrasi Kit iMCLab dengan platform IoT Blynk via Wi-Fi (ESP32/NodeMCU) untuk pemantauan dan pengendalian jarak jauh (Button, Slider, Virtual Pins).
- **Komponen Utama**:
  - `blynk_pid_control.ino`
  - `blynk_motor_interface.ino`

### Modul 04: Pemrograman OTA Berbasis Blynk

- **Fokus**: Pembaruan *firmware* secara nirkabel (*Over-The-Air*) menggunakan Blynk dan pustaka `ArduinoOTA`, memungkinkan pengunggahan kode baru tanpa koneksi kabel USB fisik.
- **Komponen Utama**:
  - `arduino_ota_blynk.ino`
  - `basic_ota_led_blink.ino`

---

## 💻 Persyaratan Hardware & Software

### Hardware

- Kit Robotika iMCLab
- Development Board (Arduino Uno / Mega / ESP32 NodeMCU)
- Cable USB Data
- Modul Driver Motor & Catu Daya Sistem

### Software & Environment

- **Arduino IDE** (v2.x disarankan)
  - Pustaka: `PID_v1`, `BlynkSimpleEsp32`, `WiFi`, `ArduinoOTA`, `ESPmDNS`
- **Python** (v3.8+)
  - Pustaka: `pyserial`, `matplotlib`, `numpy`, `jupyter`
- **Aplikasi Blynk IoT** (Mobile / Console Web)

---

## 🚀 Panduan Penggunaan

1. **Clone Repositori**:
   ```bash
   git clone https://github.com/USERNAME/UTS-Robotika.git
   cd UTS-Robotika
   ```
2. **Menjalankan Modul 01 & 03 (Arduino / ESP32)**:
   - Buka berkas `.ino` pada folder modul masing-masing di Arduino IDE.
   - Untuk Modul 03 & 04, sesuaikan parameter Wi-Fi & Blynk Auth Token:
     ```cpp
     char auth[] = "YOUR_BLYNK_AUTH_TOKEN";
     char ssid[] = "YOUR_WIFI_SSID";
     char pass[] = "YOUR_WIFI_PASSWORD";
     ```
   - Pilih *Board* dan *Port* yang sesuai, lalu tekan tombol **Upload**.
3. **Menjalankan Modul 02 (Python & Jupyter Notebook)**:
   - Install dependensi Python:
     ```bash
     pip install pyserial matplotlib numpy jupyter
     ```
   - Jalankan Jupyter Notebook:
     ```bash
     cd Modul-02_Python-iMCLab/src
     jupyter notebook experimental_analysis.ipynb
     ```
4. **Menjalankan Modul 04 (OTA Update)**:
   - Pastikan program pendukung OTA dasar telah terpasang via USB untuk kali pertama.
   - Sambungkan mikrokontroler ke jaringan Wi-Fi yang sama dengan PC.
   - Pilih port OTA nirkabel pada Arduino IDE untuk melakukan pengunggahan firmware berikutnya.

---

## 📝 Struktur Laporan Praktikum

Setiap folder modul dilengkapi dengan berkas laporan riset formal dalam format markdown yang mengikuti kerangka baku berikut:

1. **Judul Praktikum**
2. **Tujuan Praktikum**
3. **Alat dan Bahan**
4. **Dasar Teori Ringkas**
5. **Langkah Kerja**
6. **Hasil dan Pembahasan** (Tabel Data, Grafik Respon, & Foto Pengujian)
7. **Kesimpulan**
8. **Lampiran Kode Program**

---

## 👤 Penulis

- **Nama**: Muhammad Rizky Ardiansyah
- **NIM**: 23081010118
- **Kelas**: Robotika 

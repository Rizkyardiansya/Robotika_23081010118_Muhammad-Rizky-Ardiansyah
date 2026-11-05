
# README.md

## Modul 02: Pemrograman Robotika dengan Kit iMCLab Menggunakan Python

**Deskripsi**
Implementasi kontrol motor DC berbasis PID menggunakan komputer sebagai master dan ESP32 sebagai slave serial. Seluruh komputasi PID, antarmuka GUI, dan visualisasi dilakukan pada PC, sementara ESP32 hanya bertugas membaca sensor encoder dan mengeksekusi perintah PWM.

---

## Tujuan

1. Memahami komunikasi serial UART antara PC dan ESP32.
2. Membangun library Python (`imclab.py`) untuk deteksi port otomatis dan operasi read/write serial.
3. Mengimplementasikan loop PID (10 Hz) pada PC dengan GUI (Tkinter + Matplotlib) untuk tuning parameter dan visualisasi real-time.
4. Merancang firmware slave serial pada ESP32 (Arduino IDE) untuk:
   - Membaca perintah `op <pwm>` → set PWM motor (0–100%)
   - Membaca perintah `RPM` → kirim nilai RPM encoder saat ini
   - Dukungan `LED <pwm>`, `V`, `X` (stop)

---

## Komponen Utama

| File | Deskripsi |
|------|------------|
| `src/imclab.py` | Driver serial iMCLab: deteksi port otomatis, write/read perintah. |
| `src/imclab_arduino_python.ino` | Firmware slave serial untuk ESP32 (Arduino IDE). |
| `src/pid_python_controller.py` | Antarmuka GUI PID (Tkinter) + loop PID background + grafik Matplotlib. |

---

## Struktur Direktori

```
Modul-02_Python-iMCLab/
├── src/
│   ├── imclab.py                  # Library komunikasi serial
│   ├── imclab_arduino_python.ino  # Firmware Arduino slave
│   └── pid_python_controller.py   # Aplikasi GUI PID Python
├── docs/
│   ├── serial_communication_setup.png  # Konfigurasi Serial Monitor Arduino
│   └── pid_response_graph.png         # Grafik respon motor (contoh)
└── laporan/
    └── Laporan_Modul_02_Python_iMCLab.md
```

---

## Persyaratan Hardware & Software

### Hardware

- Kit iMCLab (ESP32 + driver L298N + motor DC + encoder 2 lubang)
- Kabel USB Type-C/Micro-USB (untuk upload firmware & komunikasi serial)
- Catu daya 5V–12V untuk driver motor

### Software

| Komponen | Versi | Keterangan |
|----------|-------|------------|
| Arduino IDE | 2.3.6 | `ESP32 core 2.0.11`, board `DOIT ESP32 DEVKIT V1` |
| Python | 3.13 | `pip install pyserial numpy matplotlib` |
| Library Python | `pyserial`, `numpy`, `matplotlib`, `tkinter` | CLI: `pip install pyserial numpy matplotlib` |
| Jupyter Notebook | Opsional | Untuk analisis eksperimen (contoh di ETS_Aldi_Robotika) |

---

## Instalasi & Penggunaan

### 1. Upload Firmware ke ESP32

1. Buka Arduino IDE (v2.3.6).
2. Buka file `src/imclab_arduino_python.ino`.
3. Pilih board: **DOIT ESP32 DEVKIT V1**.
4. Pilih port COM yang sesuai.
5. Klik **Upload** (upload pertama wajib menggunakan kabel USB).

### 2. Jalankan Aplikasi GUI Python

```bash
# Dari workspace UTS-Robotika
python -m pip install --upgrade pip pyserial numpy matplotlib
python -m pip install tk  # mungkin sudah termasuk di sistem operasi

# Di terminal, jalankan script GUI
python src/pid_python_controller.py
```

**Fitur Koneksi:** `imclab.py` secara otomatis mendeteksi ESP32 berdasarkan USB VID/PID (`10C4:EA60`, `1A86:55D4`, dll). Jika gagal, Anda bisa memasukkan nama port COM secara manual.

### 3. Operasional Normal

| Aksi | Bagaimana melakukannya |
|------|-------------|
| **Connect** | Klik “🔌 Connect iMCLab”. Kode secara otomatis akan membaca RPM encoder saat ini (sampling 1 Hz). |
| **Setpoint** | Geser slider atau ketik nilai pada input Setpoint (RPM). |
| **PID Params** | Edit Kp/Ki/Kd pada entry fields. Klik “Update PID Params”. |
| **Motor ON/OFF** | **ON**: Geser setpoint > 0 → PID loop kirim PWM ke motor. <br> **OFF**: Setpoint = 0 → PWM = 0. |
| **Visualisasi** | Grafik real-time: subplot atas (RPM vs setpoint), subplot bawah (usaha kontrol PWM). Diperbarui setiap 500 ms. |

### 4. Hentikan Motor Secara Aman

Klik **X** pada window GUI (memanggil `stop()` → perintah serial ‘X’ → PWM = 0) lalu tutup GUI.

---

## Cara Kerja (Diagram Alir)

```mermaid
flowchart TD
    A[Python GUI (Tkinter)] --> B[PID Loop (10 Hz) PID Loop]
    B --> C[Serial: op <pwm>]
    C --> D[ESP32 (imclab_arduino_python.ino)]
    D --> E[Motor PWM via GPIO 12]
    F[Encoder GPIO 13] --> D
    G[Serial: RPM] --> B
    H[Visualisasi Real-time] -.-> B
```

**Deskripsi Alur:**

- Python membaca RPM (`self.lab.RPM`) setiap 100 ms.
- Loop PID menghitung output PWM (0–100%) dan mengirim perintah serial `op <output>`.
- ESP32 menerima perintah `op`, menghitung `iwrite` (0–255) dan mengeksekusi PWM.
- Encoder (`pin_rpm = 13`) pada board memberikan feedback kecepatan motor.
- Visualisasi diperbarui di GUI secara asinkron (setiap 500 ms).

---

## Parameter PID (Contoh Default)

| Parameter | Nilai | Keterangan |
|-----------|-------|------------|
| Kp (Proportional) | 1.5 | Respons cepat terhadap error saat ini |
| Ki (Integral) | 0.5 | Menghilangkan steady-state error |
| Kd (Derivative) | 0.05 | Meredam overshoot dan osilasi |
| Setpoint | 1375 RPM | Target awal |
| Sampling rate PID | 10 Hz | Loop control pada 100 ms |
| Update grafik | 500 ms | Refresh GUI |

---

## Hasil Eksperimen (Contoh)

**Gambar 1: Antarmuka GUI**

![iMCLab PID Controller GUI — visualisasi RPM dan PWM](../docs/pid_response_graph.png)

*Antarmuka menampilkan setpoint (hijau putus-putus), RPM aktual (merah), dan output PWM (biru). Status koneksi terhubung.*

**Gambar 2: Konfigurasi Serial Arduino**

![Serial Communication Setup](../docs/serial_communication_setup.png)

*Serial Monitor Arduino menampilkan data respons motor: waktu sampling, pulsa encoder, RPM terukur, setpoint, dan output PWM.*

---

## Kesimpulan

**Kelebihan**
- **Fleksibilitas Tuning:** Parameter Kp/Ki/Kd dapat diubah secara langsung dari GUI tanpa perlu meng-upload ulang firmware.
- **Visualisasi Real-time:** Matplotlib langsung menampilkan hubungan antara setpoint, RPM aktual, dan output PWM.
- **Deteksi Otomatis:** `imclab.py` mendeteksi ESP32 secara otomatis, mengurangi kesalahan pengguna.
- **Transfer Komputasi:** Beban komputasi berat PID dipindahkan ke laptop, menghemat sumber daya ESP32.

**Keterbatasan**
- **Ketergantungan Kabel USB:** Kontrol jarak jauh tidak mungkin tanpa akses fisik ke port serial.
- **Delay Komunikasi:** Delay serial dapat memengaruhi stabilitas PID pada sampling rate tinggi (>50 Hz).
- **Tidak Ada OTA:** Perlu upload ulang firmware untuk memperbarui kode.

---

## Referensi & Attribution

- ETS_Aldi_Robotika (`Source/ETS_Aldi_Robotika/`) — referensi library (`imclab.py`), firmware (`imclab_arduino_python.ino`), dan laporan praktikum.
- Arduino IDE 2.3.6 + ESP32 core 2.0.11 — toolchain.
- Tkinter + Matplotlib — library GUI dan plotting.

---

## Lisensi

© 2026 Muhammad Rizky Ardiansyah  
Lisensi: MIT (sesuaikan dengan kebutuhan lisensi proyek)

---

## Kontak

Jika mengalami masalah atau ingin kolaborasi, silakan hubungi:  
**Nama:** Muhammad Rizky Ardiansyah  
**NIM:** 23081010118  
**Email:** rizkyardiansyah@yourdomain.com  
**GitHub:** github.com/yourusername/UTS-Robotika  

---

**CATATAN:** Laporan modul ini disusun berdasarkan parameter dan bukti eksperimen nyata dari iMCLab ETS_Aldi_Robotika.

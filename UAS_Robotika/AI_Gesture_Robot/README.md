# AI Gesture-Controlled Mobile Robot — Panduan Lengkap

Sistem robotika mobile yang dikendalikan menggunakan gestur tangan melalui webcam, menggunakan MediaPipe, Custom SVM Classifier (dan KNN), serta Arduino Uno.

## Daftar Isi

1. [Spesifikasi Hardware](#spesifikasi-hardware)
2. [Instalasi & Setup](#instalasi--setup)
3. [Konfigurasi](#konfigurasi)
4. [Penggunaan](#penggunaan)
5. [Troubleshooting](#troubleshooting)
6. [Keamanan & Peringatan](#keamanan--peringatan)

---

## Spesifikasi Hardware

| Komponen       | Spesifikasi              |
| -------------- | ------------------------ |
| Mikrokontroler | Arduino Uno / Compatible |
| Kamera         | USB Webcam (640×480)     |
| Komputer       | Windows (Python 3.12+)   |
| Motor          | 2× DC Motor              |
| Roda           | 2× off-road + 1× caster  |
| Motor Driver   | Driver Motor (L298N/L293D)|
| Komunikasi     | USB Serial (115200 baud) |

**Catatan Hardware:** Pastikan wiring motor driver sesuai dengan konfigurasi pin di `arduino/motor_controller.ino`.

---

## Instalasi & Setup

### 1. Prasyarat

- Python 3.12+ (cek dengan `python --version`)
- Webcam USB atau built-in
- Arduino IDE (opsional, untuk compile sketch)

### 2. Clone dan Persiapan Folder

```powershell
# Ganti <path_ke_folder_proyek> dengan lokasi folder ini
cd <path_ke_folder_proyek>
```

### 3. Buat Virtual Environment

```powershell
python -m venv .venv
.\.venv\Scripts\Activate.ps1
```

Jika error permission, jalankan PowerShell dengan Run as Administrator, atau:

```powershell
Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
```

### 4. Install Dependensi

```powershell
python -m pip install --upgrade pip
pip install -r requirements.txt
```

Proses instalasi mungkin memerlukan beberapa menit tergantung kecepatan internet.

### 5. Verifikasi Instalasi

```powershell
python -c "import cv2, mediapipe, sklearn; print('OK')"
```

Jika berhasil, akan mencetak `OK`.

---

## Konfigurasi

Semua parameter tunable ada di `config.py`. Edit file ini untuk menyesuaikan:

```python
# config.py

# Nomor COM Arduino (cek Device Manager)
SERIAL_PORT = "COM3"

# Kecepatan komunikasi serial
BAUD_RATE = 115200

# Indeks kamera (0 = webcam default)
CAMERA_INDEX = 0

# Resolusi kamera
CAMERA_WIDTH = 640
CAMERA_HEIGHT = 480

# Threshold confidence untuk prediksi gestur
CONFIDENCE_THRESHOLD = 0.75

# Interval heartbeat pengiriman perintah (ms)
HEARTBEAT_INTERVAL_MS = 100

# Timeout Arduino watchdog (ms, harus >= 3× heartbeat)
ARDUINO_WATCHDOG_MS = 500

# Jika Arduino tidak tersedia, gunakan simulation mode
SIMULATE_MODE = True
```

---

## Penggunaan

### Phase 1: Verifikasi Webcam & Deteksi Tangan

Pastikan webcam dan MediaPipe bekerja:

```powershell
python scripts\test_hand_detection.py
```

Tekan `q` untuk keluar. Jika tangan terdeteksi dengan 21 titik landmark, Phase 1 **PASS**.

### Phase 2: Pengumpulan Dataset

Kumpulkan gestur tangan dari webcam. Variasikan jarak, sudut, pencahayaan, dan posisi tangan di dalam frame.

```powershell
python scripts\collect_data.py
```

**Kontrol:**
- `1`: FORWARD (jempol ke atas)
- `2`: BACKWARD (jempol ke bawah)
- `3`: LEFT (telunjuk menunjuk kiri)
- `4`: RIGHT (telunjuk menunjuk kanan)
- `5`: STOP (telapak terbuka)
- `0`: NONE (pose random, opsional)
- `SPACE`: Pause/Resume
- `q`: Keluar

**Target:** 500 sampel per kelas (2.500 total) sangat disarankan.

Dataset disimpan ke `dataset/gesture_landmarks.csv`.

### Phase 3: Pelatihan Model

Latih model SVM dan KNN dari dataset yang dikumpulkan:

```powershell
python scripts\train_model.py
```

Model disimpan ke `models/gesture_svm.pkl` dan `models/gesture_knn.pkl` beserta metadata.

### Phase 4: Evaluasi Model

Evaluasi performa model (akurasi, precision, recall, f1-score):

```powershell
python scripts\evaluate_model.py
```

Hasil evaluasi akan disimpan di folder `results/`.

### Phase 5: Real-Time Gesture Recognition

Jalankan aplikasi pengenalan gestur real-time:

```powershell
# Dengan Arduino (jika tersedia)
python scripts\robot_controller.py

# Tanpa Arduino (mode simulasi)
python scripts\robot_controller.py --simulate
```

**Kontrol:**
- Tunjukkan gestur di depan webcam
- Landmark dan prediksi ditampilkan di overlay
- Tekan `q` untuk exit (sistem akan mengirim perintah STOP secara otomatis)

### Phase 6: Arduino Integration

#### 6a. Upload Firmware

Buka `arduino/motor_controller.ino` di Arduino IDE:

1. Tools → Board → Arduino Uno
2. Tools → Port → (Pilih port Arduino Anda)
3. Sketch → Verify
4. Sketch → Upload

**PENTING:** Pastikan wiring sesuai dengan konfigurasi pin di `arduino/motor_controller.ino`.

#### 6b. Test Serial Communication

```powershell
python scripts\test_serial.py
```

Tekan `1-5` untuk kirim command. Lihat output di Serial Monitor Arduino IDE.

### Phase 7: Full System Integration

Hubungkan robot fisik, lalu:

```powershell
# Verifikasi motor bekerja
python scripts\test_serial.py

# Jalankan gesture recognition (roda diangkat untuk keamanan)
python scripts\robot_controller.py
```

---

## Arduino Setup

### Pin Configuration

Sketch menggunakan pin berikut (sesuaikan jika menggunakan driver lain):

```cpp
const int LEFT_DIR_A  = 2;
const int LEFT_DIR_B  = 3;
const int LEFT_PWM    = 5;

const int RIGHT_DIR_A = 6;
const int RIGHT_DIR_B = 7;
const int RIGHT_PWM   = 9;
```

### Serial Protocol

Python mengirim 1 karakter ke Arduino:

| Karakter | Perintah |
| -------- | -------- |
| `1` atau `F` | FORWARD |
| `4` atau `B` | BACKWARD |
| `2` atau `L` | LEFT |
| `3` atau `R` | RIGHT |
| `0` atau `S` | STOP |

### Watchdog & Safety

- **Watchdog:** Arduino akan menghentikan motor jika tidak ada perintah selama 500ms.
- **Heartbeat:** Python mengirim perintah setiap 100ms agar robot tetap berjalan.
- **STOP Priority:** Perintah `0` atau `S` dikirim secara instan tanpa delay.

---

## Troubleshooting

### Kamera Tidak Terdeteksi
```powershell
python -c "import cv2; cap = cv2.VideoCapture(0); print('OK' if cap.isOpened() else 'GAGAL')"
```
Jika gagal, coba ubah `CAMERA_INDEX` di `config.py`.

### MediaPipe Error
```powershell
pip install --force-reinstall mediapipe==1.3.0
```

### Serial Port Tidak Ditemukan
Cek port Arduino di Device Manager dan update `SERIAL_PORT` di `config.py`.

---

## Keamanan & Peringatan

### Physical Safety
1. **Roda diangkat saat testing awal** — jangan letakkan robot di tanah sebelum verifikasi motor bekerja.
2. **Power supply terpisah** — jangan power motor dari Arduino pins. Gunakan motor driver + external power supply dengan **common ground**.
3. **Area bersih** — pastikan tidak ada halangan di sekitar robot.

### Reset Arduino
Membuka serial port akan mereset Arduino Uno. Script Python menunggu ~2 detik sebelum mengirim command pertama.

---

## File Structure

```
AI_Gesture_Robot/
├── arduino/             # Firmware Arduino
├── dataset/             # Data CSV hasil koleksi
├── models/              # File model (.pkl) & metadata
├── results/             # Laporan evaluasi & matriks
├── scripts/             # Script Python (training, testing, controller)
├── src/                 # Core logic (detector, extractor, logic, dll)
├── tests/               # Unit tests
├── config.py            # Konfigurasi utama
├── requirements.txt     # Dependensi
└── README.md            # Dokumentasi
```

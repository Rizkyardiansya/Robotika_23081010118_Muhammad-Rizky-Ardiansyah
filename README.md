# Robotika Muhammad Rizky Ardiansyah

Repositori ini merupakan koleksi proyek dan tugas praktikum mata kuliah **Robotika** milik **Muhammad Rizky Ardiansyah**. Repositori ini mencakup berbagai modul eksperimen menggunakan *kit* iMCLab, pengembangan kontrol AI, dan implementasi sistem robotika berbasis IoT.

## 📁 Struktur Utama

Proyek dibagi menjadi dua direktori utama:

- **`UTS-Robotika/`**: Berisi materi praktikum Ujian Tengah Semester (UTS) yang mencakup 4 modul eksperimen (Basic, Python, Blynk, dan OTA) menggunakan kit iMCLab/ESP32.
- **`UAS_Robotika/`**: Berisi materi Tugas Akhir Semester (UAS) yang fokus pada pengembangan robot berbasis kecerdasan buatan (*AI Gesture Control*).

## 🚀 Ringkasan Proyek

### 1. Praktikum UTS (Robotika iMCLab)
Eksplorasi kendali sistem robotika dasar, integrasi antarmuka Python untuk analisis PID, kendali nirkabel IoT berbasis Blynk, serta mekanisme *Over-The-Air* (OTA).
- **Teknologi**: Arduino IDE, ESP32, Python, Blynk IoT, ArduinoOTA.

### 2. Proyek UAS (AI Gesture Control)
Pengembangan sistem robot yang dikendalikan melalui pengenalan gestur tangan menggunakan **MediaPipe** dan **Support Vector Machine (SVM)** atau **K-Nearest Neighbors (KNN)**.
- **Teknologi**: Python, OpenCV, MediaPipe, Scikit-Learn.

---

## 🛠 Persyaratan Umum

Untuk menjalankan proyek ini, Anda memerlukan:

1. **Software**:
   - Arduino IDE (dengan library ESP32/Blynk).
   - Python 3.8+ (beserta library seperti `pyserial`, `opencv-python`, `mediapipe`, `scikit-learn`, `matplotlib`).
2. **Hardware**:
   - Kit Robotika iMCLab.
   - Development Board (ESP32/Arduino).

## 📄 Cara Menggunakan

1. **Clone repositori** ke perangkat lokal Anda.
2. **Navigasi ke folder modul** yang ingin dijalankan (`UTS-Robotika/` atau `UAS_Robotika/`).
3. **Instal dependensi** (jika ada file `requirements.txt` di sub-folder, jalankan `pip install -r requirements.txt`).
4. **Upload firmware** ke board mikrokontroler menggunakan Arduino IDE atau **jalankan skrip Python** untuk tugas berbasis AI.

---

## 👤 Penulis

**Muhammad Rizky Ardiansyah**
*NIM: 23081010118*

---
*Catatan: Dokumen detail, laporan per modul, dan panduan teknis tersedia di dalam folder masing-masing.*

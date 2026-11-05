# LAPORAN PRAKTIKUM ROBOTIKA
## MODUL 04: PEMROGRAMAN OTA BERBASIS BLYNK

---

**Nama**: Muhammad Rizky Ardiansyah  
**NIM**: 23081010118  
**Kelas**: Robotika  
**Tanggal**: 5 November 2026

---

## 1. JUDUL PRAKTIKUM

**Pembaruan Firmware Over-The-Air (OTA) Berbasis Blynk untuk Kit iMCLab: ArduinoOTA dan Blynk.Air**

---

## 2. TUJUAN PRAKTIKUM

1. Memahami konsep Over-The-Air (OTA) update untuk ESP32 tanpa koneksi fisik USB.
2. Mengimplementasikan OTA menggunakan library `ArduinoOTA` (OTA lokal via WiFi).
3. Mengimplementasikan OTA berbasis cloud menggunakan `Blynk.Edgent` dan `Blynk.Air`.
4. Membedakan antara ArduinoOTA (OTA lokal) dan Blynk.Air (OTA cloud) dalam hal keamanan, kemudahan, dan keterbatasan.
5. Mengupdate firmware ESP32 secara nirkabel menggunakan:
   - Arduino IDE via network port (ArduinoOTA).
   - Blynk.Console via menu Blynk.Air (Blynk.Edgent).

---

## 3. ALAT DAN BAHAN

| No. | Komponen | Spesifikasi | Jumlah |
|-----|----------|-------------|--------|
| 1 | Kit iMCLab | ESP32 DevKit V1 + Driver L298N + Motor DC + Encoder 2 lubang | 1 set |
| 2 | Jaringan WiFi 2.4 GHz | ESP32 dan laptop harus berada di jaringan yang sama | 1 akses |
| 3 | Laptop/PC | Arduino IDE 2.3.6 terinstall | 1 unit |
| 4 | Akun Blynk IoT | Free tier (blynk.cloud) | 1 akun |
| 5 | Template Blynk | "Quickstart Template" (ID: TMPL60XTXooZG) | 1 template |
| 6 | Arduino IDE | v2.3.6 dengan ESP32 core 2.0.11 | Software |
| 7 | Blynk Library | `Blynk by Volodymyr Shymanskyy` v1.3.2 | Software |
| 8 | Partition Table | Minimal SPIFFS (1.9MB APP with OTA) | Konfigurasi |

### Pin Mapping Kit iMCLab

| Fungsi | GPIO ESP32 | Keterangan |
|--------|------------|------------|
| Motor IN1 | GPIO 27 | Kontrol arah maju |
| Motor IN2 | GPIO 26 | Kontrol arah mundur |
| Motor EN (PWM) | GPIO 12 | Enable motor (PWM 30 kHz, 8-bit, channel 8) |
| Encoder | GPIO 13 | Sensor RPM (Interrupt RISING, 2 lubang) |
| LED Indikator | GPIO 2 | Status aktivitas (channel 1 Edgent) |

---

## 4. DASAR TEORI

### 4.1 Over-The-Air (OTA) Update

**OTA (Over-The-Air)** adalah proses pembaruan firmware perangkat secara nirkabel tanpa perlu koneksi fisik USB/serial. Pada ESP32, OTA menggunakan:

1. **WiFi Connection**: ESP32 terhubung ke jaringan WiFi lokal.
2. **Port OTA**: ArduinoOTA menggunakan port UDP 3232.
3. **mDNS**: ESP32 mendaftarkan hostname (contoh: `esp32-ota`) ke jaringan.
4. **Partition Table**: ESP32 menggunakan dual-partition system (factory + OTA) untuk fail-safe.

**Cara Kerja OTA:**
1. ESP32 menerima firmware baru via WiFi.
2. Firmware disimpan di slot OTA partition.
3. ESP32 reboot dan memuat firmware baru dari OTA partition.
4. Slot lama tetap tersedia untuk rollback jika diperlukan.

### 4.2 ArduinoOTA Library

**ArduinoOTA** adalah library bawaan ESP32 core untuk OTA update via WiFi.

**API Utama:**
```cpp
#include <ArduinoOTA.h>

// Setup
ArduinoOTA.setHostname("esp32-ota");
ArduinoOTA.setPassword("IoTOTA");  // Proteksi OTA

// Callback
ArduinoOTA.onStart([]() { /* ... */ });
ArduinoOTA.onEnd([]() { /* ... */ });
ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) { /* ... */ });
ArduinoOTA.onError([](ota_error_t error) { /* ... */ });

ArduinoOTA.begin();

// Loop
ArduinoOTA.handle();  // Wajib dipanggil setiap loop
```

**Cara Upload via Arduino IDE:**
1. Upload firmware pertama kali via USB.
2. Buka Serial Monitor, catat IP address.
3. Tools → Port → Pilih "esp32-ota at 192.168.x.x".
4. Edit kode, lalu Upload lagi (via WiFi).

### 4.3 Blynk.Edgent & Blynk.Air

**Blynk.Edgent** adalah firmware template dari Blynk untuk ESP32 yang menyediakan:
- **WiFi Provisioning**: Configure WiFi via Blynk App (Blynk.Inject).
- **OTA Update**: Update firmware via Blynk.Console (Blynk.Air).
- **Telemetry**: Kirim sensor data ke Blynk Cloud.

**Blynk.Air** adalah fitur OTA cloud dari Blynk:
- Firmware baru di-upload via Blynk.Console.
- ESP32 menerima URL firmware via `BLYNK_WRITE(InternalPinOTA)`.
- ESP32 download firmware via HTTP dan flash ke OTA partition.

**API Blynk.Edgent:**
```cpp
#include <BlynkEdgent.h>

// Setup
BlynkEdgent.begin();

// Loop
BlynkEdgent.run();
```

**Blynk.Air Workflow:**
1. Blynk.Console → Device → Firmware → Export Compiled Binary.
2. Export firmware sebagai `.bin` file.
3. Blynk.Console → Device → OTA → Pilih firmware.
4. ESP32 download firmware dan reboot.

### 4.4 Dual-Partition OTA System

**ESP32 Partition Table** untuk OTA:

| Partition | Size | Type | SubType | Description |
|-----------|------|------|---------|-------------|
| nvs | 20K | data | nvs | NVS storage |
| phy_init | 4K | data | phy_init | PHY init data |
| factory | 1.5M | app | factory | Factory firmware |
| ota_0 | 1.5M | app | ota_0 | OTA firmware slot 0 |
| ota_1 | 1.5M | app | ota_1 | OTA firmware slot 1 |

**Cara Kerja:**
1. Firmware awal di-flash ke `factory` partition.
2. Setelah OTA, firmware baru di-flash ke `ota_0` atau `ota_1`.
3. ESP32 reboot dan memuat firmware dari slot OTA.
4. `factory` partition tetap tersedia sebagai fallback.

### 4.5 LEDC Channel Conflict

**ESP32 LEDC** memiliki 8 channel (0-7) untuk PWM. Blynk.Edgent menggunakan channel 1 untuk LED indikator. Oleh karena itu, motor PWM harus menggunakan channel lain (misal: channel 8).

**Konflik yang Harus Dihindari:**
- Channel 1: LED indikator Edgent
- Channel 8: Motor PWM (tidak konflik)

### 4.6 Partition Table Minimal SPIFFS

Untuk OTA dengan Blynk.Edgent, partition table **Minimal SPIFFS (1.9MB APP with OTA)** harus digunakan:
- File: `partitions_two_ota.csv`
- App size: 1.9MB per partition
- OTA: 2x 1.9MB (ota_0 + ota_1)

**Cara Konfigurasi di Arduino IDE:**
1. Tools → Partition Scheme → "Minimal SPIFFS (1.9MB OTA with 190KB RAM)".
2. Upload firmware (OTA partition akan terbentuk otomatis).

---

## 5. LANGKAH KERJA

### 5.1 Persiapan Hardware & Software

1. **Siapkan Kit iMCLab**: ESP32, motor DC, encoder, driver L298N.
2. **Siapkan WiFi**: Pastikan jaringan WiFi 2.4 GHz tersedia.
3. **Install Arduino IDE** v2.3.6.
4. **Install ESP32 Core** v2.0.11.
5. **Install Blynk Library** v1.3.2 (via Library Manager).
6. **Buat Template Blynk**: "Quickstart Template" (ID: TMPL60XTXooZG).

### 5.2 Konfigurasi Partition Table

1. Tools → Partition Scheme → "Minimal SPIFFS (1.9MB OTA with 190KB RAM)".
2. Pastikan partition table `partitions_two_ota.csv` terpilih.

### 5.3 Program 1: `basic_ota_led_blink.ino` (ArduinoOTA)

**Tujuan**: Demonstrasi OTA basic dengan ArduinoOTA library.

1. Buka file `basic_ota_led_blink.ino` di Arduino IDE.
2. **Edit Konfigurasi Wi-Fi:**

```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```

3. Pilih board: **DOIT ESP32 DEVKIT V1**.
4. Pilih port COM yang sesuai.
5. Klik **Upload** (upload pertama wajib via USB).
6. Buka Serial Monitor (115200 baud) → catat IP address ESP32 (contoh: `192.168.1.100`).
7. Tools → Port → Pilih "esp32-ota at 192.168.1.100".
8. Edit kode (misal: ubah `BLINK_INTERVAL = 200` menjadi `500`).
9. Upload lagi → Firmware baru akan di-push via WiFi.
10. LED akan berkedip lebih lambat (500 ms).

### 5.4 Program 2: `arduino_ota_blynk.ino` (Blynk.Air)

**Tujuan**: Demonstrasi OTA berbasis cloud via Blynk.Air.

1. Buka file `arduino_ota_blynk.ino` di Arduino IDE.
2. **Edit Konfigurasi WiFi (opsional, karena pakai Blynk.Inject):**

```cpp
const char* ssid = "YOUR_WIFI_SSID";  // Bisa diisi atau kosong
const char* password = "YOUR_WIFI_PASSWORD";
```

3. **Edit Blynk Template ID dan Auth Token (jika menggunakan template sendiri):**

```cpp
#define BLYNK_TEMPLATE_ID "TMPL60XTXooZG"
#define BLYNK_TEMPLATE_NAME "Quickstart Template"
#define BLYNK_FIRMWARE_VERSION "0.1.0"  // Naikkan tiap OTA
```

4. Pilih board: **ESP32 Dev Module**.
5. Pilih Partition Scheme: "Minimal SPIFFS (1.9MB OTA with 190KB RAM)".
6. Klik **Upload** (via USB pertama kali).
7. Buka Serial Monitor → ESP32 akan auto-connect ke WiFi via Blynk.Inject.
8. Download aplikasi **Blynk IoT** di smartphone.
9. Login dengan akun Blynk yang sama.
10. Pilih device "Quickstart Template" → ikuti provisioning WiFi.
11. ESP32 akan terhubung ke Blynk Cloud.

### 5.5 Update Firmware via ArduinoOTA (Modul 1)

1. Setelah upload pertama via USB, buka Serial Monitor.
2. Catat IP address ESP32 (contoh: `192.168.1.100`).
3. Tools → Port → Pilih "esp32-ota at 192.168.1.100".
4. Edit kode (misal: ubah interval LED).
5. Upload lagi → Progress upload akan muncul di Serial Monitor.
6. ESP32 akan reboot otomatis dan menjalankan firmware baru.

**Keuntungan ArduinoOTA:**
- Tidak perlu kabel USB untuk update berikutnya.
- Cocok untuk perangkat yang sudah terpasang.
- Protokol UDP 3232, mDNS hostname.

**Keterbatasan ArduinoOTA:**
- Hanya berfungsi jika firmware aktif dan WiFi terhubung.
- Tidak ada fail-safe otomatis (jika firmware crash, OTA tidak bisa).
- Tidak ada rollback otomatis.

### 5.6 Update Firmware via Blynk.Air (Modul 2)

1. **Export Firmware dari Arduino IDE:**
   - Sketch → Export Compiled Binary.
   - File `.bin` akan tersimpan di folder sketch.

2. **Upload via Blynk.Console:**
   - Buka [blynk.cloud](https://blynk.cloud).
   - Tab **Devices** → Pilih device → **OTA**.
   - Klik **Choose File** → Pilih firmware `.bin`.
   - Klik **Upload Firmware**.
   - Tunggu hingga progress 100%.

3. **ESP32 akan:**
   - Menerima URL firmware via `BLYNK_WRITE(InternalPinOTA)`.
   - Disconnect dari Blynk Cloud.
   - Download firmware via HTTP.
   - Flash ke OTA partition.
   - Reboot dan jalankan firmware baru.

4. **Verifikasi:**
   - Serial Monitor menampilkan log OTA.
   - Firmware version di Serial Monitor bertambah (contoh: `0.1.0` → `0.1.1`).

**Keuntungan Blynk.Air:**
- OTA via cloud, tidak perlu tahu IP ESP32.
- Proteksi Blynk Cloud (username/password).
- Multi-device OTA dari satu dashboard.
- Rollback otomatis (jika firmware baru gagal, ESP32 reboot ke slot lama).

**Keterbatasan Blynk.Air:**
- Ketergantungan pada Blynk Cloud (jika down, OTA tidak bisa).
- Butuh akun Blynk (gratis tier tersedia).
- Firmware version harus naik tiap update.

### 5.7 Troubleshooting

| Masalah | Penyebab | Solusi |
|---------|----------|--------|
| ESP32 tidak muncul di network port Arduino IDE | WiFi tidak terhubung | Cek ssid/password di kode |
| OTA gagal dengan error "Begin Failed" | Space tidak cukup | Gunakan partition Minimal SPIFFS |
| OTA gagal dengan error "Auth Failed" | Password salah | Cek password OTA di kode |
| Firmware tidak update setelah OTA | Version tidak naik | Naikkan `BLYNK_FIRMWARE_VERSION` |
| LED indikator tidak nyala setelah OTA | LEDC channel konflik | Gunakan channel 8 untuk motor, channel 1 untuk LED |

---

## 6. HASIL DAN PEMBAHASAN

### 6.1 Hasil Upload ArduinoOTA via WiFi

**Gambar 1: Upload ArduinoOTA 100% Done**

![Arduino IDE — OTA upload OTA-Blink 100% Done](../docs/arduino_ota_upload_100_percent.png)

**Deskripsi:**
- Arduino IDE menampilkan progress upload firmware via WiFi dari 96% hingga 100% selesai.
- Board yang digunakan: **ESP32 Dev Module** via network port **192.168.1.100**.
- Port yang tampil di status bar: `ESP32 Dev Module on 192.168.1.100` — membuktikan koneksi OTA via network berhasil.
- Setelah upload selesai, ESP32 reboot otomatis dan menjalankan firmware baru.

**Analisis:**
- ArduinoOTA memungkinkan pembaruan firmware ESP32 secara penuh melalui jaringan WiFi lokal.
- Delay upload tergantung pada ukuran firmware dan kecepatan WiFi.
- Firmware baru langsung aktif setelah reboot (tidak perlu upload manual via USB berikutnya).

### 6.2 Hasil Upload Firmware via Blynk.Air

**Gambar 2: Pengunggahan Firmware via Blynk.Air**

![Pengunggahan firmware versi 0.1.1 pada menu Blynk.Air (OTA)](../docs/blynk_air_upload_OTA.png)

**Deskripsi:**
- Blynk.Console menampilkan progress upload firmware 0.1.1 via Blynk.Air.
- Firmware `.bin` diekspor dari Arduino IDE dan di-upload via Blynk.Console.
- Device "IMCLab OTA" berhasil menerima firmware baru.

**Gambar 3: Dashboard Blynk Web Template IMCLab OTA**

![Tampilan dashboard web pada template IMCLab OTA](../docs/tampilan_dashboard_web_IMCLab_OTA.png)

**Deskripsi:**
- Dashboard Blynk.Console menampilkan template "IMCLab OTA" dengan:
  - Slider PWM (V0): Kecepatan motor (0-100%).
  - Gauge RPM (V1): RPM aktual.
  - Tombol Stop (V2): Hentikan motor.
  - Switch Motor ON/OFF (V3): Nyalakan/matikan motor.
- Status device: **Online**.

**Gambar 4: Status Firmware Setelah OTA**

![Perangkat menjalankan firmware versi 0.1.1 setelah OTA](../docs/firmware_0.1.1_setelah_OTA.png)

**Deskripsi:**
- Device menjalankan firmware versi 0.1.1 (versi baru).
- LED indikator menyala, menandakan firmware aktif.
- Serial Monitor menampilkan log firmware yang baru.

**Analisis:**
- Blynk.Air memungkinkan OTA firmware dari mana saja selama ada internet.
- Proses OTA cloud lebih aman karena proteksi Blynk Cloud.
- Firmware version tracking memastikan update diterapkan dengan benar.

### 6.3 Hasil Konfigurasi Blynk Console Info Template

**Gambar 5: Halaman Info Template IMCLab OTA**

![Halaman Info template IMCLab OTA pada Blynk.Console](../docs/blynk_console_info_IMCLab_OTA.png)

**Deskripsi:**
- Halaman info template menampilkan:
  - Template ID: TMPL60XTXooZG.
  - Datastream V0-V6 yang dikonfigurasi.
  - Firmware version tracking.
  - OTA status device.

**Analisis:**
- Konfigurasi datastream sangat penting untuk integrasi Blynk.Air.
- Firmware version harus naik tiap update untuk Blynk.Air menerima firmware baru.

### 6.4 Perbandingan ArduinoOTA vs Blynk.Air

| Aspek | ArduinoOTA | Blynk.Air |
|-------|------------|-----------|
| **Lokasi OTA** | Jaringan WiFi lokal | Blynk Cloud (internet) |
| **Protokol** | UDP 3232 | HTTPS (HTTP + TLS) |
| **Keamanan** | Password OTA (plaintext/sha256) | Username/password Blynk Cloud |
| **IP ESP32** | Perlu diketahui | Tidak perlu (via Blynk Cloud) |
| **Mudah Digunakan** | Sedang (perlu tahu IP) | Mudah (via Blynk.Console) |
| **Fail-Safe** | Tidak ada rollback otomatis | OTA partition rollback otomatis |
| **Ketergantungan** | WiFi lokal | WiFi lokal + internet |
| **Biaya** | Gratis | Gratis (tier free Blynk) |
| **Cocok untuk** | Development, testing | Production, remote deployment |

**Kesimpulan Perbandingan:**
- **ArduinoOTA**: Cocok untuk development dan testing. Mudah di-setup dan tidak tergantung cloud.
- **Blynk.Air**: Cocok untuk production dan deployment jarak jauh. Lebih aman dan mudah digunakan.

### 6.5 Analisis LEDC Channel Conflict

**Masalah Konflik Channel:**
- Blynk.Edgent menggunakan `BOARD_LEDC_CHANNEL_1` untuk LED indikator.
- Jika motor PWM juga menggunakan channel 1, akan terjadi konflik.

**Solusi:**
- Motor PWM: Gunakan channel 8 (tidak konflik).
- LED indikator: Gunakan channel 1 (Blynk.Edgent).

**Contoh Kode:**
```cpp
// LED indikator (channel 1)
ledcSetup(1, freq, resolution);
ledcAttachPin(2, 1);  // GPIO 2

// Motor PWM (channel 8, tidak konflik)
ledcSetup(8, freq, resolution);
ledcAttachPin(12, 8);  // GPIO 12
```

### 6.6 Analisis Partition Table Minimal SPIFFS

**Partition Table untuk OTA:**

| Partition | Size | Type | SubType | Description |
|-----------|------|------|---------|-------------|
| nvs | 20K | data | nvs | NVS storage |
| phy_init | 4K | data | phy_init | PHY init data |
| factory | 1.5M | app | factory | Factory firmware |
| ota_0 | 1.5M | app | ota_0 | OTA firmware slot 0 |
| ota_1 | 1.5M | app | ota_1 | OTA firmware slot 1 |

**Analisis:**
- App size: 1.5MB per partition (total 3MB untuk dual OTA).
- OTA partition otomatis terbentuk saat upload pertama kali.
- Minimal SPIFFS: 190KB untuk filesystem (bisa digunakan untuk konfigurasi JSON, HTML, dll).

**Ukuran Firmware:**
- Firmware dasar: ~500 KB.
- Firmware + Blynk: ~1.2 MB.
- Total firmware (dual partition): ~2.4 MB.

### 6.7 Keamanan OTA

**Risiko Keamanan:**
- OTA tanpa proteksi: Orang lain dapat upload firmware ke ESP32.
- Firmware yang tidak valid: ESP32 crash jika firmware tidak kompatibel.

**Mitigasi:**
1. **Password OTA**: Gunakan `ArduinoOTA.setPassword("IoTOTA")` untuk proteksi.
2. **Partition Table**: Gunakan dual OTA untuk rollback otomatis.
3. **Version Tracking**: Naikkan firmware version tiap update.
4. **Blynk Cloud**: Gunakan Blynk.Air untuk proteksi username/password.

---

## 7. KESIMPULAN

1. **ArduinoOTA** berhasil diimplementasikan untuk pembaruan firmware ESP32 secara nirkabel via WiFi lokal. Port UDP 3232 dan mDNS hostname (`esp32-ota`) memungkinkan Arduino IDE mendeteksi board sebagai network port.

2. **Blynk.Air** (Blynk.Edgent) berhasil diimplementasikan untuk OTA berbasis cloud. ESP32 terhubung ke Blynk Cloud dan menerima firmware baru via HTTP tanpa perlu tahu IP ESP32.

3. **Dual-Partition OTA System** (factory + ota_0 + ota_1) menyediakan fail-safe otomatis. Jika firmware baru gagal, ESP32 reboot ke slot lama.

4. **LEDC Channel Conflict** dapat terjadi jika motor PWM dan LED indikator menggunakan channel yang sama. Solusi: Gunakan channel 8 untuk motor dan channel 1 untuk LED.

5. **Partition Table Minimal SPIFFS (1.9MB OTA)** harus digunakan untuk OTA dengan Blynk.Edgent. Partition table otomatis terbentuk saat upload pertama kali.

6. **Kelebihan ArduinoOTA:**
   - Tidak tergantung cloud.
   - Mudah di-setup untuk development.
   - Cocok untuk perangkat di jaringan lokal.

7. **Kelebihan Blynk.Air:**
   - OTA via internet, tidak perlu tahu IP ESP32.
   - Proteksi Blynk Cloud (username/password).
   - Multi-device OTA dari satu dashboard.
   - Rollback otomatis jika firmware baru gagal.

8. **Keterbatasan ArduinoOTA:**
   - Hanya berfungsi jika firmware aktif dan WiFi terhubung.
   - Tidak ada rollback otomatis (jika firmware crash, OTA tidak bisa).
   - Perlu tahu IP ESP32 untuk upload.

9. **Keterbatasan Blynk.Air:**
   - Ketergantungan pada Blynk Cloud (jika down, OTA tidak bisa).
   - Butuh akun Blynk (gratis tier tersedia).
   - Firmware version harus naik tiap update.

10. **Rekomendasi Penggunaan:**
    - Gunakan ArduinoOTA untuk development dan testing.
    - Gunakan Blynk.Air untuk production dan deployment jarak jauh.
    - Kombinasikan keduanya: Development via ArduinoOTA, deployment via Blynk.Air.

11. **Keamanan:** Jangan hardcode password WiFi dan Auth Token di kode yang di-upload ke repository publik. Gunakan `.gitignore` atau placeholder.

---

## 8. LAMPIRAN KODE PROGRAM

### Lampiran A: `basic_ota_led_blink.ino` (ArduinoOTA)

```cpp
/*
  OTA-Blink — Basic Over-The-Air Update ESP32
  Modul 04: Pemrograman OTA Berbasis Blynk
*/

#include <WiFi.h>
#include <ESPmDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* ota_hostname = "esp32-ota";
const char* ota_password = "IoTOTA";

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  // ... (kode lengkap di file src/basic_ota_led_blink.ino)
}

void loop() {
  ArduinoOTA.handle();  // Wajib dipanggil setiap loop
  // ... (blink LED)
}
```

*(Kode lengkap tersedia di file `src/basic_ota_led_blink.ino`)*

### Lampiran B: `arduino_ota_blynk.ino` (Blynk.Air)

```cpp
/*
  iMCLab + ESP32 + OTA via Blynk.Air (Blynk.Edgent)
  Modul 04: Pemrograman OTA Berbasis Blynk
*/

#define BLYNK_TEMPLATE_ID     "TMPL60XTXooZG"
#define BLYNK_FIRMWARE_VERSION "0.1.0"

#include <BlynkEdgent.h>

// ... (kode lengkap di file src/arduino_ota_blynk.ino)

void setup() {
  // ... (setup motor, encoder)
  BlynkEdgent.begin();
}

void loop() {
  BlynkEdgent.run();  // Wajib dipanggil setiap loop
}
```

*(Kode lengkap tersedia di file `src/arduino_ota_blynk.ino`)*

---

**CATATAN AKHIR:**

Praktikum ini menunjukkan pentingnya OTA untuk deployment ESP32 di lapangan. ArduinoOTA cocok untuk development lokal, sementara Blynk.Air cocok untuk production dan deployment jarak jauh. Kombinasi keduanya memberikan fleksibilitas maksimal untuk development dan deployment.

---

**REFERENSI:**

1. ESP32 Arduino OTA Documentation, Espressif Systems, 2024.
2. Blynk.Edgent Documentation, Blynk Inc., 2024.
3. Blynk.Air OTA Guide, Blynk Inc., 2024.
4. ESP32 Partition Table, Espressif Systems, 2024.
5. LEDC PWM ESP32, Espressif Systems, 2024.

---

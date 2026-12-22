# PROJECT ROADMAP — AI Gesture-Controlled Mobile Robot

> Sumber: `TASK.md` (syarat) + `AGENTS.md` (aturan kerja, menang bila bertentangan).
> Status: `[ ]` belum dikerjakan, `[~]` sebagian, `[x]` selesai & teruji (dibedakan per kategori tes).

## Fakta lingkungan yang sudah diverifikasi (2026-09-22)

- Python 3.12.10 (MSVC build) tersedia di `C:\Users\ACER\AppData\Local\Programs\Python\Python312\python.exe`.
- Terpasang: `opencv-python 5.1.0`, `numpy 2.5.3`, `pandas 3.0.6`, `pyserial 3.5`, `mediapipe 1.3.0`, `scikit-learn 1.10.0`, `joblib`, `pytest 9.2.0`.
- Tidak ada webcam/Arduino yang bisa diakses dari sesi ini → semua tes hardware ditandai `NOT RUN — requires user`.
- 18 tes software deterministik (pytest): feature extraction, gesture logic, serial controller (mock), config consistency — SEMUA PASS (0.83 s).

## Fase (urut, satu per satu)

- [x] F1 Environment: cek kompatibilitas versi lib, pasang dependensi (venv), verifikasi import.
- [x] F2 Modul inti `src/`: `hand_detector.py` (2 API MediaPipe), `feature_extractor.py` (normalisasi tanpa rotasi), `model_utils.py`, `serial_controller.py` (thread + heartbeat), `gesture_logic.py` (smoothing + timeout → STOP).
- [x] F3 `config.py` + `scripts/preprocess.py` + `scripts/collect_data.py` + `scripts/train_model.py` + `scripts/evaluate_model.py`.
- [x] F4 `scripts/robot_controller.py` (real-time, `--simulate`, overlay lengkap).
- [x] F5 `arduino/motor_controller.ino` (abstraksi hardware, watchdog non-blocking, tanpa `delay()`).
- [x] F6 Test software (`tests/`), `results/TEST_REPORT.md`, `README.md` (Bahasa Indonesia, perintah PowerShell), `.gitignore`, `requirements.txt`.
- [ ] F7 Commit + laporan akhir (tree, file, perintah per fase, keterbatasan, info hardware yang masih kurang).

## Konflik TASK.md ↔ AGENTS.md (AGENTS.md menang)

1. Heartbeat serial: TASK.md bilang "jangan kirim perintah sama berulang"; AGENTS.md 4.1 menang — heartbeat 100 ms, STOP selalu langsung.
2. CSV: TASK.md minta `63 fitur + label`; AGENTS.md 4.2 menang — tambah kolom `session_id`, evaluasi pakai GroupKFold.
3. Normalisasi: TASK.md 5.2 tidak menyebut rotasi; AGENTS.md 4.3 menang — jangan rotate-normalize.
4. Deteksi tangan: TASK.md 5.1 "MediaPipe Hands"; AGENTS.md 4.7 menang — deteksi API yang benar-benar terpasang, isolasi di `src/hand_detector.py`.
5. Kandidat driver motor: TASK.md menyebut L298N/L293D/TB6612FNG; AGENTS.md 6 menang — JANGAN dianggap pasti, pakai placeholder yang jelas.

## Asumsi (dicatat, bukan ditebak)

- Driver motor belum diketahui. Sketch `motor_controller.ino` akan menyebut dirinya "NOT VERIFIED FOR PHYSICAL USE".
- `scripts/PraktekGerakDevice.py` dan `scripts/PraktekYOLO.py` adalah eksperimen lama (protocol `1..5` + `0`, YOLO) — tidak dihapus, tidak dipakai pipeline.
- Firmware yang lama memakai pin ESP32 + `ledcSetup`/`ledcAttachPin` (bukan Arduino Uno API) dan `delay()` di loop → tidak aman sesuai syarat; akan diganti dengan sketch baru yang netral.

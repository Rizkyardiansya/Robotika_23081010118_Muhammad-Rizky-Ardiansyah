"""
Driver komunikasi serial untuk Kit iMCLab (ESP32 slave Arduino).

Mendukung deteksi otomatis USB VID/PID dan operasi read/write perintah serial.
Digunakan pada Modul 02: Kontrol PID berbasis Python.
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
    """Kelas utama untuk berkomunikasi dengan firmware ESP32 Arduino iMCLab."""

    def __init__(self, port=None, baud=115200):
        """Buat koneksi serial ke iMCLab.

        Jika port tidak diberikan, deteksi otomatis berdasarkan USB VID/PID.
        Baud rate default: 115200.
        """
        if port is None:
            port = self.find_port()
        print("Opening connection...")
        self.sp = serial.Serial(port=port, baudrate=baud, timeout=2)
        self.sp.flushInput()
        self.sp.flushOutput()
        time.sleep(2)
        print(f"iMCLab connected via Arduino on port {port}")

    def find_port(self):
        """Deteksi COM port berdasarkan USB VID/PID yang dikenali Arduino/ESP32.

        Mengenali beberapa platform hardware yang umum:
          - Arduino Uno (16D0:0613)
          - Arduino HDuino (1A86:7523)
          - Arduino Leonardo (2341:8036)
          - ESP32 (10C4:EA60)
          - ESP32 (1A86:55D4) — Tipe berbeda
        """
        found = False
        for port in list(list_ports.comports()):
            # Arduino Uno
            if port[2].startswith('USB VID:PID=16D0:0613'):
                port_name = port[0]
                found = True
            # Arduino HDuino
            elif port[2].startswith('USB VID:PID=1A86:7523'):
                port_name = port[0]
                found = True
            # Arduino Leonardo
            elif port[2].startswith('USB VID:PID=2341:8036'):
                port_name = port[0]
                found = True
            # ESP32
            elif port[2].startswith('USB VID:PID=10C4:EA60'):
                port_name = port[0]
                found = True
            # ESP32 - Tipe lain
            elif port[2].startswith('USB VID:PID=1A86:55D4'):
                port_name = port[0]
                found = True
        if not found:
            print("Port COM Arduino tidak ditemukan.")
            print("Pastikan kabel USB terpasang.")
            print("--- Daftar Port Serial ---")
            for port in list(serial.tools.list_ports.comports()):
                print(f"{port[0]} {port[1]} {port[2]}")
            print("Untuk Windows:")
            print("  Buka device manager → Ports (COM & LPT)")
            print("  Cari COM port Arduino (contoh: COM4)")
            print("Untuk MacOS:")
            print("  Buka terminal → ls /dev/.")
            print("  Cari /dev/tty.usbmodem* atau /dev/tty.usbserial*.")
            print("Untuk Linux:")
            print("  Buka terminal → ls /dev/tty*.")
            print("  Cari /dev/ttyUSB* atau /dev/ttyACM*.")
            print("")
            # Inpu
            try:
                port_name = input("Masukkan nama port: ")
            except:
                port_name = "COM3"  # default fallback Windows
        return port_name

    def stop(self):
        """Kirim perintah 'X' untuk menghentikan motor."""
        return self.read('X')

    def version(self):
        """Kembalikan respons firmware."""
        return self.read('V')

    @property
    def RPM(self):
        """Baca nilai RPM langsung dari ESP32.

        Mengirim perintah 'RPM' lalu baca baris angka.
        """
        rpm_str = self.read('RPM')
        try:
            self._RPM = float(rpm_str)
        except (ValueError, TypeError):
            self._RPM = 0.0
        return self._RPM

    def LED(self, pwm):
        """Kirim perintah LED pada ESP32 (untuk indikator eksternal opsional)."""
        pwm = max(0.0, min(100.0, pwm)) / 2.0
        self.write('LED', pwm)
        return pwm

    def op(self, pwm):
        """Atur duty cycle motor. pwm: 0–100% (float)."""
        pwm = max(0.0, min(100.0, pwm))
        self.write('op', pwm)
        return pwm

    def save_txt(self, t, u, y, sp):
        """Simpan data ke file CSV.

        Parameter:
          t  : waktu (array/list detik)
          u  : usaha kontrol (PWM %)
          y  : RPM (array/list float)
          sp : setpoint (array/list float)
        """
        data = np.vstack((t, u, y, sp))
        data = data.T
        header = "Time (sec), Ouput Controller (%), RPM (rpm), Set Point (rpm)"
        np.savetxt('data.txt', data, delimiter=',', header=header, comments='')

    def read(self, cmd):
        """Kirim perintah dan baca respons baris.

        Contoh: read('RPM') → string angka RPM.
        """
        cmd_str = self.build_cmd_str(cmd, '')
        try:
            self.sp.write(cmd_str.encode())
            self.sp.flush()
        except Exception:
            return None
        line = self.sp.readline().decode('UTF-8').replace("\r\n", "")
        return line

    def write(self, cmd, pwm):
        """Kirim perintah bersama parameter PWM.

        Contoh: write('op', 55.0) → kirim "op 55.0\n".
        """
        cmd_str = self.build_cmd_str(cmd, (pwm,))
        try:
            self.sp.write(cmd_str.encode())
            self.sp.flush()
        except:
            return None
        return self.sp.readline().decode('UTF-8').replace("\r\n", "")

    def build_cmd_str(self, cmd, args=None):
        """Buat string perintah serial.

        Args:
          cmd (str): Perintah (misal: 'RPM', 'op')
          args (tuple/list): Argumen opsional.
        """
        if args:
            args_str = ' '.join(map(str, args))
        else:
            args_str = ''
        return f"{cmd} {args_str}\n"

    def close(self):
        """Tutup koneksi serial dan catat."""
        try:
            self.sp.close()
            print("Arduino disconnected successfully")
        except:
            print("Problems disconnecting from Arduino.")
            print("Please unplug and reconnect Arduino.")
        return True

    # Alias untuk kemudahan (mungkin digunakan oleh pengguna)
    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_val, exc_tb):
        self.close()
        return False
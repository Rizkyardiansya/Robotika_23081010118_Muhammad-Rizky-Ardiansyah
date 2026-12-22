"""
Modul 02: Pemrograman Robotika dengan Kit iMCLab Menggunakan Python

Implementasi GUI berbasis Tkinter untuk kontrol motor DC PID (Transfer komputasi PID dari ESP32 ke Python).

Arsitektur:
  Laptop — Python: GUI + PID loop (10 Hz) + Serial → ESP32 slave
  ESP32 — Arduino: Hanya menerima perintah `op`/`RPM` via serial, PWM motor via GPIO 12, sensor encoder GPIO 13.
"""

import tkinter as tk
from tkinter import ttk, messagebox
import time
import threading
import numpy as np
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
from matplotlib.figure import Figure

# ---------------------------------------------------------------------------
# Import driver komunikasi serial iMCLab (dari ETS_Aldi_Robotika/python arduino - PID python)
# ---------------------------------------------------------------------------
import sys
import os
sys.path.append(os.path.join(os.path.dirname(__file__), '..', 'src'))

try:
    from imclab import iMCLab
except ImportError:
    # Fallback: import dari direktori sumber jika tidak ditemukan di lokasi relatif
    try:
        from Source.ETS_Aldi_Robotika.python_arduino_PID_python.imclab import iMCLab
    except ImportError:
        messagebox.showerror("Error", "File library imclab.py tidak ditemukan. Letakkan imclab.py di direktori yang sama.")
        sys.exit(1)


class PIDApp:
    """GUI berbasis Tkinter untuk kontrol motor DC PID dengan Kit iMCLab."""

    def __init__(self, root):
        self.root = root
        self.root.title("iMCLab — PID Controller Interface (Python)")
        self.root.geometry("1000x700")
        self.root.resizable(False, False)

        # --- VARIABEL PID DEFAULT ---
        self.kp = 1.5
        self.ki = 0.5
        self.kd = 0.05
        self.setpoint = 0.0
        self.running = False
        self.lab = None
        self.error = 0.0
        self.integral = 0.0
        self.prev_error = 0.0
        self.dt = 0.0
        self.last_time = 0.0

        # Data Log untuk Grafik
        self.time_data = []
        self.sp_data = []
        self.rpm_data = []
        self.out_data = []
        self.start_time = 0.0
        self.window_size = 100  # Menampilkan 100 data terakhir

        # --- SETUP LAYOUT GUI ---
        self.create_widgets()

        # Inisialisasi protokol tutup aplikasi
        self.root.protocol("WM_DELETE_WINDOW", self.on_close)

    # -----------------------------------------------------------------------
    # Dibantu oleh: tkinter/ttk untuk semua widget UI
    # -----------------------------------------------------------------------
    def create_widgets(self):
        # 1. FRAME KONTROL (kiri)
        control_frame = ttk.LabelFrame(self.root, text="Parameter Kontrol PID & GUI")
        control_frame.pack(side=tk.LEFT, fill=tk.Y, padx=10, pady=10)

        # Status Koneksi
        self.btn_connect = ttk.Button(control_frame, text="🔌 Connect iMCLab", command=self.connect_arduino)
        self.btn_connect.pack(pady=10, fill=tk.X)
        self.lbl_status = ttk.Label(control_frame, text="Status: Disconnected", foreground="red", font=("Arial", 10))
        self.lbl_status.pack(pady=5)
        ttk.Separator(control_frame, orient='horizontal').pack(fill='x', pady=10)

        # Setpoint melalui Slider dan Entry
        ttk.Label(control_frame, text="Setpoint (RPM):", font=("Arial", 10, "bold")).pack(anchor='w', pady=5)
        self.scale_sp = tk.Scale(control_frame, from_=0, to=10000, orient=tk.HORIZONTAL,
                                command=self.update_params, font=("Arial", 9))
        self.scale_sp.set(0)
        self.scale_sp.pack(fill=tk.X, pady=5)
        self.entry_sp = ttk.Entry(control_frame)
        self.entry_sp.insert(0, str(self.setpoint))
        self.entry_sp.pack(fill=tk.X, pady=2)
        self.entry_sp.bind('<Return>', self.update_params)

        # Parameter PID via Entry fields
        ttk.Separator(control_frame, orient='horizontal').pack(fill='x', pady=15)
        ttk.Label(control_frame, text="Parameter PID:", font=("Arial", 10, "bold")).pack(anchor='w', pady=5)
        
        self.create_param_row(control_frame, "Kp (Proportional):", "1.5", 'self.kp')
        self.create_param_row(control_frame, "Ki (Integral):", "0.5", 'self.ki')
        self.create_param_row(control_frame, "Kd (Derivative):", "0.05", 'self.kd')

        ttk.Button(control_frame, text="Update PID Params", command=self.update_params).pack(pady=15, fill=tk.X)

        # Realtime indicators
        ttk.Separator(control_frame, orient='horizontal').pack(fill='x', pady=15)
        self.lbl_rpm = ttk.Label(control_frame, text="RPM: 0", font=("Arial", 16, "bold"), foreground="blue")
        self.lbl_rpm.pack(pady=10)
        self.lbl_out = ttk.Label(control_frame, text="Output: 0%", font=("Arial", 14), foreground="green")
        self.lbl_out.pack(pady=5)

        # 2. FRAME GRAFIK (kanan)
        plot_frame = ttk.LabelFrame(self.root, text="Visualisasi Real-time (RPM & PWM)")
        plot_frame.pack(side=tk.RIGHT, fill=tk.BOTH, expand=True, padx=10, pady=10)

        self.fig = Figure(figsize=(6, 8), dpi=100)
        self.ax1 = self.fig.add_subplot(211)
        self.ax1.set_title("Respon Motor DC iMCLab (RPM)")
        self.ax1.set_ylabel("RPM")
        self.ax1.set_xlabel("")
        self.line_sp, = self.ax1.plot([], [], 'g--', linewidth=2, label='Setpoint')
        self.line_rpm, = self.ax1.plot([], [], 'r-', linewidth=2, label='RPM Aktual')
        self.ax1.legend(loc='upper right')
        self.ax1.grid(True, alpha=0.5)

        self.ax2 = self.fig.add_subplot(212)
        self.ax2.set_title("Usaha Kontrol (Output PWM)")
        self.ax2.set_ylabel("PWM (%)")
        self.ax2.set_xlabel("")
        self.ax2.set_ylim(0, 105)
        self.line_out, = self.ax2.plot([], [], 'b-', linewidth=2, label='Output')
        self.ax2.fill_between([], [], color='blue', alpha=0.2)
        self.ax2.legend(loc='upper right')
        self.ax2.grid(True, alpha=0.5)

        self.canvas = FigureCanvasTkAgg(self.fig, master=plot_frame)
        self.canvas.draw()
        self.canvas.get_tk_widget().pack(side=tk.TOP, fill=tk.BOTH, expand=True)

    def create_param_row(self, parent, label_text, default_value, attr_name):
        """Helper: Membuat baris input parameter PID."""
        ttk.Label(parent, text=label_text).pack(anchor='w')
        entry = ttk.Entry(parent)
        entry.insert(0, default_value)
        entry.pack(fill=tk.X, pady=2)
        # Simpan referensi entry pada instance
        setattr(self, attr_name.replace('self.', '').replace(' ', '_'), entry)
        entry.bind('<Return>', self.update_params)

    # -----------------------------------------------------------------------
    # Koneksi & Kontrol Serial (imclab)
    # -----------------------------------------------------------------------
    def connect_arduino(self):
        """Buat koneksi serial ke ESP32 iMCLab (deteksi otomatis)."""
        try:
            self.lab = iMCLab()
            self.lbl_status.config(text="Status: Connected ✅", foreground="green")
            self.btn_connect.config(state=tk.DISABLED)
            self.running = True
            self.start_time = time.time()
            self.last_time = self.start_time
            self.pid_thread = threading.Thread(target=self.pid_loop, daemon=True)
            self.pid_thread.start()
            self.animate_plot()
        except Exception as e:
            messagebox.showerror("Connection Error", f"Gagal terhubung ke iMCLab:\n{e}")

    # -----------------------------------------------------------------------
    # Loop PID (10 Hz)
    # -----------------------------------------------------------------------
    def pid_loop(self):
        """Loop kontrol PID berjalan di thread background."""
        while self.running and self.lab:
            current_time = time.time()
            self.dt = current_time - self.last_time

            if self.dt >= 0.1:  # Sampling 10 Hz
                try:
                    current_rpm = self.lab.RPM
                except Exception:
                    current_rpm = 0.0

                # Hitung PID
                self.error = self.setpoint - current_rpm
                P = self.kp * self.error

                # Anti-windup untuk Integral term
                self.integral += self.error * self.dt
                self.integral = max(-100, min(100, self.integral))
                I = self.ki * self.integral

                D = self.kd * (self.error - self.prev_error) / self.dt if self.dt > 0 else 0.0

                output = P + I + D
                output = max(0.0, min(100.0, output))

                self.lab.op(output)

                # Simpan data untuk grafik
                elapsed = current_time - self.start_time
                self.update_data_arrays(elapsed, self.setpoint, current_rpm, output)

                # Perbarui label UI di thread utama
                self.root.after(0, self.update_labels, current_rpm, output)

                self.prev_error = self.error
                self.last_time = current_time

            time.sleep(0.01)

    # -----------------------------------------------------------------------
    # Update label RPM dan Output
    # -----------------------------------------------------------------------
    def update_labels(self, rpm, out):
        self.lbl_rpm.config(text=f"RPM: {rpm:.0f}")
        self.lbl_out.config(text=f"Output: {out:.1f}%")

    # -----------------------------------------------------------------------
    # Loop grafik (diperbarui setiap 500 ms)
    # -----------------------------------------------------------------------
    def animate_plot(self):
        if not self.running:
            return

        # Update data garis pada kedua subplot
        self.line_sp.set_data(self.time_data, self.sp_data)
        self.line_rpm.set_data(self.time_data, self.rpm_data)
        self.line_out.set_data(self.time_data, self.out_data)

        # Tentukan skala sumbu Y otomatis
        if self.sp_data:
            all_rpm = self.sp_data + self.rpm_data
            self.ax1.set_ylim(0, max(3000, max(all_rpm)) + 200)
            self.ax1.set_xlim(min(self.time_data), max(self.time_data) + 1)

        self.ax2.set_xlim(min(self.time_data), max(self.time_data) + 1)

        self.canvas.draw()
        self.root.after(500, self.animate_plot)

    # -----------------------------------------------------------------------
    # Array data log (simpan N data terakhir)
    # -----------------------------------------------------------------------
    def update_data_arrays(self, t, sp, rpm, out):
        self.time_data.append(t)
        self.sp_data.append(sp)
        self.rpm_data.append(rpm)
        self.out_data.append(out)

        if len(self.time_data) > self.window_size:
            self.time_data.pop(0)
            self.sp_data.pop(0)
            self.rpm_data.pop(0)
            self.out_data.pop(0)

    # -----------------------------------------------------------------------
    # Update parameter dari slider/entry
    # -----------------------------------------------------------------------
    def update_params(self, event=None):
        try:
            self.setpoint = float(self.scale_sp.get())
            self.entry_sp.delete(0, tk.END)
            self.entry_sp.insert(0, str(self.setpoint))

            self.kp = float(self.ent_kp.get())
            self.ki = float(self.ent_ki.get())
            self.kd = float(self.ent_kd.get())
        except ValueError:
            messagebox.showwarning("Warning", "Parameter PID tidak valid. Gunakan angka." )

    # -----------------------------------------------------------------------
    # Cleanup saat GUI ditutup
    # -----------------------------------------------------------------------
    def on_close(self):
        self.running = False
        if self.lab:
            try:
                self.lab.op(0)
                self.lab.close()
            except Exception:
                pass
        self.root.destroy()

    # -----------------------------------------------------------------------
    # MAIN (untuk standalone test)
    # -----------------------------------------------------------------------
    def main():
        root = tk.Tk()
        app = PIDApp(root)
        root.mainloop()


if __name__ == "__main__":
    PIDApp.main()
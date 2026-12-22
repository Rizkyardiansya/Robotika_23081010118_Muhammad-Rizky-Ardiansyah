"""Serial communication with the Arduino.

Design (AGENTS 4.1 and section 5):
- A background thread re-sends the active command at a fixed heartbeat
  interval so the Arduino watchdog never trips while a command is held.
- Changes are sent immediately, never throttled.
- STOP is always sent immediately and is never debounced.
- If the port cannot be opened the controller falls back to simulation
  mode instead of crashing.
"""

import time
import threading
import serial

import config


class SerialController:
    """Thread-safe serial writer with heartbeat and simulation fallback."""

    def __init__(self, port=None, baudrate=None, simulate=False, reset_wait=2.0):
        self.port = port or config.SERIAL_PORT
        self.baudrate = baudrate or config.BAUD_RATE
        self.simulate = simulate
        self.reset_wait = reset_wait
        self.ser = None
        self.current_cmd = config.GESTURE_TO_COMMAND["STOP"]
        self.running = False
        self.thread = None
        self.lock = threading.Lock()
        self.last_error = None

        if not self.simulate:
            try:
                self.ser = serial.Serial(
                    self.port, self.baudrate, timeout=config.SERIAL_TIMEOUT
                )
                # Opening the port resets an Arduino Uno. Motors must be off
                # during this window; pin states at boot depend on the driver
                # wiring (see README safety section).
                time.sleep(self.reset_wait)
                print(f"[Serial] Connected to {self.port} at {self.baudrate} baud")
            except Exception as exc:
                print(
                    f"[Serial WARNING] Could not open {self.port}: {exc}. "
                    "Falling back to SIMULATION mode."
                )
                self.simulate = True
                self.ser = None
                self.last_error = str(exc)

    @property
    def status(self):
        """Human readable connection status for the overlay."""
        if self.simulate:
            return "SIMULATION"
        if self.ser is not None and self.ser.is_open:
            return "CONNECTED"
        return "ERROR"

    def start(self):
        """Start the heartbeat thread."""
        if self.running:
            return
        self.running = True
        self.thread = threading.Thread(target=self._heartbeat_loop, daemon=True)
        self.thread.start()

    def send_command(self, cmd_bytes):
        """Send a command immediately and make it the active heartbeat command."""
        with self.lock:
            self.current_cmd = cmd_bytes
            if self.ser is not None and self.ser.is_open:
                try:
                    self.ser.write(cmd_bytes)
                except Exception as exc:
                    self.last_error = str(exc)
                    print(f"[Serial ERROR] Failed to send {cmd_bytes!r}: {exc}")

    def _heartbeat_loop(self):
        """Re-send the active command at a fixed interval."""
        interval = config.HEARTBEAT_INTERVAL_MS / 1000.0
        while self.running:
            with self.lock:
                cmd = self.current_cmd

            if not self.simulate and self.ser is not None and self.ser.is_open:
                try:
                    self.ser.write(cmd)
                except Exception as exc:
                    self.last_error = str(exc)
                    print(f"[Serial HEARTBEAT ERROR]: {exc}")

            # Sleep in small slices so stop() is responsive.
            if self.running:
                time.sleep(interval)

    def stop(self):
        """Send STOP, stop the heartbeat thread and close the port."""
        stop_cmd = config.GESTURE_TO_COMMAND["STOP"]
        self.send_command(stop_cmd)
        self.running = False

        if self.thread is not None and self.thread.is_alive():
            self.thread.join(timeout=0.5)

        if self.ser is not None and self.ser.is_open:
            try:
                self.ser.write(stop_cmd)
                self.ser.close()
                print("[Serial] Port closed safely.")
            except Exception:
                pass

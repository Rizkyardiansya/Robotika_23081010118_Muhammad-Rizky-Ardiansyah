"""Tests for SerialController using a fake serial port (no hardware).

The fake port records writes; no real COM port is opened.
"""

import time

import pytest

import config
import src.serial_controller as sc


class FakeSerial:
    def __init__(self, *args, **kwargs):
        self.is_open = True
        self.writes = []

    def write(self, data):
        self.writes.append(data)

    def close(self):
        self.is_open = False


@pytest.fixture
def fake_serial(monkeypatch):
    monkeypatch.setattr(sc.serial, "Serial", FakeSerial)
    monkeypatch.setattr(sc.config, "HEARTBEAT_INTERVAL_MS", 10)
    return FakeSerial


def test_send_command_writes_immediately(fake_serial):
    ctrl = sc.SerialController(simulate=False, reset_wait=0)
    ctrl.send_command(b"F")
    assert ctrl.ser.writes[-1] == b"F"
    assert ctrl.current_cmd == b"F"
    ctrl.stop()


def test_stop_not_throttled(fake_serial):
    ctrl = sc.SerialController(simulate=False, reset_wait=0)
    ctrl.send_command(b"F")
    ctrl.send_command(b"S")
    ctrl.send_command(b"S")
    assert ctrl.ser.writes[-1] == b"S"
    assert ctrl.ser.writes.count(b"S") >= 2
    ctrl.stop()


def test_heartbeat_repeats_active_command(fake_serial):
    ctrl = sc.SerialController(simulate=False, reset_wait=0)
    ctrl.send_command(b"L")
    ctrl.start()
    time.sleep(0.08)
    ctrl.running = False
    ctrl.stop()
    # Active command must have been re-sent by the heartbeat thread.
    assert ctrl.ser.writes.count(b"L") >= 2


def test_simulation_mode_opens_no_port(monkeypatch):
    def boom(*a, **k):
        raise AssertionError("serial.Serial must not be called in simulate mode")

    monkeypatch.setattr(sc.serial, "Serial", boom)
    ctrl = sc.SerialController(simulate=True)
    assert ctrl.status == "SIMULATION"
    assert ctrl.ser is None
    ctrl.send_command(b"F")  # must not raise
    ctrl.stop()


def test_fallback_to_simulation_on_open_failure(monkeypatch):
    def boom(*a, **k):
        raise OSError("port busy")

    monkeypatch.setattr(sc.serial, "Serial", boom)
    ctrl = sc.SerialController(simulate=False, reset_wait=0)
    assert ctrl.simulate is True
    assert ctrl.status == "SIMULATION"
    ctrl.stop()

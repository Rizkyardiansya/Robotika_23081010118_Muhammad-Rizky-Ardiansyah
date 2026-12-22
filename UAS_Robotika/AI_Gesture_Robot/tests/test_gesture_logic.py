"""Tests for temporal smoothing / safety logic."""

import pytest

from src.gesture_logic import GestureLogic


class FakeClock:
    def __init__(self, t=0.0):
        self.t = t

    def __call__(self):
        return self.t

    def advance(self, dt):
        self.t += dt


def test_stop_has_absolute_priority():
    clock = FakeClock()
    logic = GestureLogic(window_size=5, min_consecutive=3, conf_threshold=0.7,
                         no_hand_timeout=1.5, time_fn=clock)
    # Build up a movement state
    for _ in range(5):
        logic.update("FORWARD", 0.9)
    assert logic.current_state == "FORWARD"
    # STOP must take effect immediately
    status, cmd = logic.update("STOP", 0.99)
    assert cmd == "STOP"
    assert status == "STOP"


def test_no_hand_timeout_forces_stop():
    clock = FakeClock()
    logic = GestureLogic(window_size=3, min_consecutive=2, conf_threshold=0.7,
                         no_hand_timeout=1.0, time_fn=clock)
    for _ in range(3):
        logic.update("FORWARD", 0.9)
    assert logic.current_state == "FORWARD"

    clock.advance(0.5)
    _, cmd = logic.update(None, 0.0)
    assert cmd == "FORWARD"  # still within timeout

    clock.advance(0.6)  # total 1.1s > 1.0
    status, cmd = logic.update(None, 0.0)
    assert cmd == "STOP"
    assert "STOP" in status


def test_low_confidence_does_not_change_command():
    clock = FakeClock()
    logic = GestureLogic(window_size=3, min_consecutive=2, conf_threshold=0.8,
                         no_hand_timeout=1.0, time_fn=clock)
    for _ in range(3):
        logic.update("LEFT", 0.9)
    assert logic.current_state == "LEFT"

    status, cmd = logic.update("RIGHT", 0.3)  # low confidence
    assert cmd == "LEFT"
    assert status == "UNKNOWN"


def test_movement_needs_stable_frames():
    clock = FakeClock()
    logic = GestureLogic(window_size=5, min_consecutive=3, conf_threshold=0.7,
                         no_hand_timeout=2.0, time_fn=clock)
    _, cmd = logic.update("RIGHT", 0.9)
    assert cmd == "STOP"  # not stable yet
    _, cmd = logic.update("RIGHT", 0.9)
    assert cmd == "STOP"
    _, cmd = logic.update("RIGHT", 0.9)
    assert cmd == "RIGHT"  # 3rd consecutive stable frame

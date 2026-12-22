"""Tests for config consistency rules."""

import config


def test_watchdog_at_least_3x_heartbeat():
    assert config.ARDUINO_WATCHDOG_MS >= 3 * config.HEARTBEAT_INTERVAL_MS


def test_gesture_to_command_has_all_classes():
    for cls in config.CLASSES:
        assert cls in config.GESTURE_TO_COMMAND
    assert "NONE" in config.GESTURE_TO_COMMAND


def test_stop_command_is_s():
    assert config.GESTURE_TO_COMMAND["STOP"] == b"S"

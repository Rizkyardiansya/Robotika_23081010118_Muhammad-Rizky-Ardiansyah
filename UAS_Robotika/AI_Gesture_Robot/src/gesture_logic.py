"""Temporal smoothing and safety decision logic.

Responsibilities:
- Sliding window majority vote over recent predictions.
- Minimum consecutive stable frames before a movement command is issued.
- Confidence threshold rejection (low confidence -> UNKNOWN, no new command).
- NONE class -> no new command (AGENTS 4.5).
- Hand loss / unknown state beyond timeout -> STOP.
- STOP has absolute priority: bypasses smoothing, debounce and throttling.
"""

import time
from collections import deque, Counter

import config


class GestureLogic:
    """Turns raw per-frame predictions into a stable robot command."""

    def __init__(self, window_size=None, min_consecutive=None,
                 conf_threshold=None, no_hand_timeout=None, time_fn=None):
        self.window_size = window_size if window_size is not None else config.SMOOTHING_WINDOW_SIZE
        self.min_consecutive = min_consecutive if min_consecutive is not None else config.MIN_CONSECUTIVE_FRAMES
        self.conf_threshold = conf_threshold if conf_threshold is not None else config.CONFIDENCE_THRESHOLD
        self.no_hand_timeout = no_hand_timeout if no_hand_timeout is not None else config.NO_HAND_TIMEOUT_SEC
        # Injectable clock keeps tests deterministic.
        self._time = time_fn or time.time

        self.history = deque(maxlen=self.window_size)
        self.last_valid_time = self._time()
        self.current_state = "STOP"
        self.consecutive_count = 0
        self.last_candidate = None

    def update(self, predicted_label, confidence):
        """Process one frame prediction.

        Args:
            predicted_label: class name, or None when no hand is detected.
            confidence: model confidence in [0, 1].

        Returns:
            (status, command) tuple where status is a display string
            (NO HAND / UNKNOWN / <CLASS>) and command is the class
            actually authorized to drive the robot.
        """
        now = self._time()

        # --- No hand detected -------------------------------------------------
        if predicted_label is None:
            if now - self.last_valid_time > self.no_hand_timeout:
                self._force_stop()
                return "NO HAND (STOP)", "STOP"
            return "NO HAND", self.current_state

        # --- Low confidence or NONE class: no new command --------------------
        if predicted_label == "NONE":
            if now - self.last_valid_time > self.no_hand_timeout:
                self._force_stop()
                return "UNKNOWN (STOP)", "STOP"
            return "UNKNOWN", self.current_state

        if confidence < self.conf_threshold:
            if now - self.last_valid_time > self.no_hand_timeout:
                self._force_stop()
                return "UNKNOWN (STOP)", "STOP"
            return "UNKNOWN", self.current_state

        # --- Valid, confident prediction -------------------------------------
        self.last_valid_time = now

        # STOP bypasses all smoothing (absolute priority).
        if predicted_label == "STOP":
            self._force_stop()
            return "STOP", "STOP"

        self.history.append(predicted_label)

        if predicted_label == self.last_candidate:
            self.consecutive_count += 1
        else:
            self.last_candidate = predicted_label
            self.consecutive_count = 1

        # Movement command requires a stable, majority-backed prediction.
        if len(self.history) >= self.min_consecutive:
            most_common, _ = Counter(self.history).most_common(1)[0]
            if self.consecutive_count >= self.min_consecutive and most_common == predicted_label:
                self.current_state = most_common

        return predicted_label, self.current_state

    def _force_stop(self):
        """Reset to STOP and clear all smoothing state."""
        self.current_state = "STOP"
        self.history.clear()
        self.consecutive_count = 0
        self.last_candidate = None

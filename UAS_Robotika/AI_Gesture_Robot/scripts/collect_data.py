"""Interactive dataset collection.

Controls:
    1 = FORWARD, 2 = BACKWARD, 3 = LEFT, 4 = RIGHT, 5 = STOP,
    0 = NONE (optional rejection class), SPACE = pause, q = quit.

Only frames with a valid 21-landmark detection are saved. Capture is
throttled to avoid near-duplicate floods. Rows are appended to the CSV
without rewriting the whole file.

Reminder: vary distance, angle, frame position and lighting, and start a
new session (new run) for each setup change so the session split is valid.
"""

import os
import sys
import time
import argparse
from datetime import datetime

import cv2
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import config
from src.hand_detector import HandDetector
from src.feature_extractor import extract_features
from preprocess import FEATURE_COLS, LABEL_COL, SESSION_COL, validate_csv

MIN_CAPTURE_INTERVAL = 0.1  # seconds between saved samples


class DataCollector:
    def __init__(self, session_id=None, min_interval=MIN_CAPTURE_INTERVAL):
        self.detector = HandDetector()
        self.dataset_path = config.DATASET_PATH
        self.session_id = session_id or datetime.now().strftime("%Y%m%d_%H%M%S")
        self.min_interval = min_interval
        self.paused = False
        self.current_label = None
        self.last_capture_time = 0.0
        self.class_counts = {name: 0 for name in config.CLASSES}

        os.makedirs(config.DATASET_DIR, exist_ok=True)
        self.has_header = os.path.exists(self.dataset_path) and os.path.getsize(self.dataset_path) > 0

    def _append_row(self, features, label_idx):
        """Append one normalized sample to the CSV without rewriting it."""
        row = np.append(features, [label_idx])
        line = ",".join(str(v) for v in row) + f",{self.session_id}\n"

        with open(self.dataset_path, "a", newline="") as f:
            if not self.has_header:
                header = ",".join(FEATURE_COLS + [LABEL_COL, SESSION_COL]) + "\n"
                f.write(header)
                self.has_header = True
            f.write(line)

    def _try_capture(self, landmarks):
        # Capture only when a label was explicitly selected (1-5 or 0).
        # This avoids flooding the dataset with accidental NONE samples.
        if self.current_label is None:
            return

        if time.time() - self.last_capture_time < self.min_interval:
            return

        features = extract_features(landmarks)
        label_idx = config.CLASSES.index(self.current_label)
        self._append_row(features, label_idx)
        self.class_counts[self.current_label] += 1
        self.last_capture_time = time.time()

    def run(self):
        cap = cv2.VideoCapture(config.CAMERA_INDEX)
        if not cap.isOpened():
            print("[ERROR] Could not open camera. Check CAMERA_INDEX in config.py")
            return

        print("[Collector] Keys: 1..5 = labels, 0 = NONE, SPACE = pause, q = quit")
        print(f"[Collector] Session: {self.session_id}")
        print("[Collector] Vary distance, angle, position and lighting. "
              "Start a new session for each setup change.")

        try:
            while True:
                ret, frame = cap.read()
                if not ret:
                    print("[ERROR] Failed to read frame.")
                    break

                # Landmarks are detected on the original frame; preview is
                # mirrored only for user comfort (AGENTS 4.4).
                landmarks = self.detector.detect(frame)

                status = "NO HAND"
                if landmarks is not None:
                    status = (f"HAND DETECTED | Label: {self.current_label} | "
                              f"Paused: {self.paused}")
                    if not self.paused:
                        self._try_capture(landmarks)
                    frame = self.detector.draw_landmarks(frame, landmarks)

                if config.MIRROR_PREVIEW:
                    frame = cv2.flip(frame, 1)

                cv2.putText(frame, status, (10, 30),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)
                counts_text = "  ".join(f"{k}:{v}" for k, v in self.class_counts.items())
                cv2.putText(frame, counts_text, (10, 60),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
                cv2.putText(frame, f"Session: {self.session_id}", (10, 90),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)

                cv2.imshow("Data Collection", frame)
                key = cv2.waitKey(1) & 0xFF

                if ord('1') <= key <= ord('5'):
                    idx = key - ord('1')  # '1' -> CLASSES[0] = FORWARD
                    self.current_label = config.CLASSES[idx]
                    self.paused = False
                    print(f"[LABEL] {self.current_label}")
                elif key == ord('0') and "NONE" in config.CLASSES:
                    self.current_label = "NONE"
                    self.paused = False
                    print("[LABEL] NONE")
                elif key == ord(' '):
                    self.paused = not self.paused
                    print(f"[PAUSE] paused={self.paused}")
                elif key in (ord('q'), 27):
                    break
        finally:
            cap.release()
            cv2.destroyAllWindows()

        self._report()

    def _report(self):
        print(f"[DONE] Dataset: {self.dataset_path}")
        print(f"[STATS] session={self.session_id} counts={self.class_counts}")
        if self.has_header:
            try:
                validate_csv(self.dataset_path)
                print("[VALIDATE] Dataset passed validation.")
            except Exception as exc:
                print(f"[VALIDATE] Dataset validation failed: {exc}")
        else:
            print("[VALIDATE] No data collected; nothing to validate.")


def main():
    parser = argparse.ArgumentParser(description="Collect gesture landmark dataset.")
    parser.add_argument("--session", default=None,
                        help="Override session_id (default: timestamp).")
    args = parser.parse_args()
    collector = DataCollector(session_id=args.session)
    collector.run()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\n[INTERRUPT] Stopped by user.")
        sys.exit(0)

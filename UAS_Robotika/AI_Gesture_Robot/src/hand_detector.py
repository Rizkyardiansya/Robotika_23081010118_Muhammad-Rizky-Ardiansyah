"""Hand detection using MediaPipe HandLandmarker.

Isolates MediaPipe API choice (legacy vs Tasks) so the rest of the
codebase does not care which version is installed.
"""

import os
import cv2
import numpy as np
import mediapipe as mp
from mediapipe.tasks import python as mp_tasks
from mediapipe.tasks.python import vision

import config


class HandDetector:
    """Detects hand landmarks from a BGR image using MediaPipe Tasks API."""

    def __init__(self, model_path=None, max_num_hands=1, min_detection_confidence=0.5):
        self.model_path = model_path or config.LANDMARKER_MODEL_PATH
        if not os.path.exists(self.model_path):
            raise FileNotFoundError(f"Model file not found: {self.model_path}")

        base_options = mp_tasks.BaseOptions(model_asset_path=self.model_path)
        options = vision.HandLandmarkerOptions(
            base_options=base_options,
            running_mode=vision.RunningMode.IMAGE,
            num_hands=max_num_hands,
            min_hand_detection_confidence=min_detection_confidence,
        )
        self.detector = vision.HandLandmarker.create_from_options(options)

    def detect(self, bgr_image):
        """Detect hand landmarks from a BGR image.

        Returns a list of 21 (x, y, z) tuples in [0, 1] normalized coordinates,
        or None if no hand is detected.
        """
        rgb_image = cv2.cvtColor(bgr_image, cv2.COLOR_BGR2RGB)
        mp_image = mp.Image(image_format=mp.ImageFormat.SRGB, data=rgb_image)
        result = self.detector.detect(mp_image)

        if not result.hand_landmarks:
            return None

        # Return the first hand only (max_num_hands=1)
        landmarks = result.hand_landmarks[0]
        points = [(lm.x, lm.y, lm.z) for lm in landmarks]
        return points

    def draw_landmarks(self, bgr_image, points):
        """Draw landmarks and connections onto the BGR image."""
        if not points:
            return bgr_image

        h, w, _ = bgr_image.shape
        # Draw landmark points
        for idx, (x, y, _) in enumerate(points):
            cx, cy = int(x * w), int(y * h)
            cv2.circle(bgr_image, (cx, cy), 5, (0, 255, 0), -1)
            cv2.circle(bgr_image, (cx, cy), 2, (0, 0, 255), -1)

        # Connections (simplified hand skeleton)
        connections = [
            (0, 1), (1, 2), (2, 3), (3, 4),        # Thumb
            (0, 5), (5, 6), (6, 7), (7, 8),        # Index
            (5, 9), (9, 10), (10, 11), (11, 12),   # Middle
            (9, 13), (13, 14), (14, 15), (15, 16), # Ring
            (13, 17), (17, 18), (18, 19), (19, 20), # Pinky
            (0, 17),                                # Palm
        ]
        for start_idx, end_idx in connections:
            pt1 = (int(points[start_idx][0] * w), int(points[start_idx][1] * h))
            pt2 = (int(points[end_idx][0] * w), int(points[end_idx][1] * h))
            cv2.line(bgr_image, pt1, pt2, (255, 255, 0), 2)

        return bgr_image

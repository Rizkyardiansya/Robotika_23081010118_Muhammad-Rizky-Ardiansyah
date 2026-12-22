# config.py — Centralized configuration for AI_Gesture_Robot
# All tunable parameters live here. Nothing hardcoded elsewhere.

import os

# Directories
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
MODELS_DIR = os.path.join(BASE_DIR, "models")
DATASET_DIR = os.path.join(BASE_DIR, "dataset")
RESULTS_DIR = os.path.join(BASE_DIR, "results")

# MediaPipe model
LANDMARKER_MODEL_PATH = os.path.join(MODELS_DIR, "hand_landmarker.task")

# Serial communication
SERIAL_PORT = "COM3"
BAUD_RATE = 115200
SERIAL_TIMEOUT = 1.0  # seconds
# Python heartbeat interval (ms). Must stay consistent with Arduino watchdog.
HEARTBEAT_INTERVAL_MS = 100
# Arduino watchdog timeout (ms). Must be >= 3x heartbeat interval.
ARDUINO_WATCHDOG_MS = 500

# Camera
CAMERA_INDEX = 0
CAMERA_WIDTH = 640
CAMERA_HEIGHT = 480
# Mirror preview is for display only. Landmarks for features must come
# from a consistent frame orientation between collection and inference.
# Convention: landmarks are extracted from the original (unmirrored) frame.
# The preview is mirrored for user comfort.
MIRROR_PREVIEW = True
MAX_NUM_HANDS = 1

# Model paths
MODEL_SVM_PATH = os.path.join(MODELS_DIR, "gesture_svm.pkl")
MODEL_KNN_PATH = os.path.join(MODELS_DIR, "gesture_knn.pkl")
DATASET_PATH = os.path.join(DATASET_DIR, "gesture_landmarks.csv")

# Gesture classes and command mapping
# TASK.md §8: single-character serial protocol (F/B/L/R/S).
CLASSES = ["FORWARD", "BACKWARD", "LEFT", "RIGHT", "STOP"]
# Optional sixth class for rejection training, controlled here.
USE_NONE_CLASS = False
if USE_NONE_CLASS:
    CLASSES.append("NONE")
GESTURE_TO_COMMAND = {
    "FORWARD": b"F",
    "BACKWARD": b"B",
    "LEFT": b"L",
    "RIGHT": b"R",
    "STOP": b"S",
    "NONE": b"S",   # maps to no new command (AGENTS 4.5)
}

# Confidence threshold for rejection
CONFIDENCE_THRESHOLD = 0.75

# Temporal smoothing
SMOOTHING_WINDOW_SIZE = 5
MIN_CONSECUTIVE_FRAMES = 3
NO_HAND_TIMEOUT_SEC = 1.5

# Simulation mode fallback
SIMULATE_MODE = True

# Random seed for reproducibility
RANDOM_SEED = 42

# Feature configuration
# Z coordinate is noisy; set to False to ablate and report effect.
INCLUDE_Z = True
FEATURE_DIM = 63 if INCLUDE_Z else 42

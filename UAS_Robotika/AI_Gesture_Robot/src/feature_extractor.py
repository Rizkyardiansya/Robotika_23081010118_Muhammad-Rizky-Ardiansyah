"""Feature extraction: normalize 21 hand landmarks.

Normalization rules (AGENTS 4.3):
- Translate so wrist (landmark 0) is the origin.
- Divide by hand scale (wrist -> middle-finger MCP distance).
- Do NOT rotate-normalize (orientation must be preserved so
  thumbs-up and thumbs-down remain distinguishable).
- Z coordinate is kept by default but can be ablated via config.
"""

import numpy as np

import config


def extract_features(landmarks, include_z=None):
    """Normalize 21 hand landmarks into a 1-D feature vector.

    Args:
        landmarks: list of 21 (x, y, z) tuples.
        include_z: override config.INCLUDE_Z if provided.

    Returns:
        np.ndarray of shape (FEATURE_DIM,) with dtype float32.
    """
    if landmarks is None or len(landmarks) != 21:
        raise ValueError("Expected 21 landmarks.")

    use_z = include_z if include_z is not None else config.INCLUDE_Z

    coords = np.array(landmarks, dtype=np.float32)
    wrist = coords[0]

    # Translate wrist to origin
    translated = coords - wrist

    # Scale by wrist -> middle-finger MCP (landmark 9) distance
    scale = np.linalg.norm(coords[9] - coords[0])
    if scale < 1e-6:
        scale = 1.0

    normalized = translated / scale

    if not use_z:
        normalized = normalized[:, :2]

    return normalized.flatten()

"""Tests for feature extraction normalization.

These are synthetic/unit tests (no webcam, no dataset files).
"""

import numpy as np
import pytest

import config
from src.feature_extractor import extract_features


def _make_hand(scale=1.0, offset=(0.0, 0.0, 0.0), z=0.1):
    """Create a synthetic 21-landmark hand with a known geometry."""
    # Simple deterministic layout: wrist at origin, MCP/index spread.
    base = np.array([
        [0.0, 0.0, 0.0],   # 0 wrist
        [0.1, -0.1, z], [0.2, -0.2, z], [0.3, -0.3, z], [0.4, -0.4, z],  # thumb
        [0.2, 0.1, z], [0.2, 0.2, z], [0.2, 0.3, z], [0.2, 0.4, z],      # index
        [0.1, 0.1, z], [0.1, 0.2, z], [0.1, 0.3, z], [0.1, 0.4, z],      # middle (9 is MCP)
        [0.0, 0.1, z], [0.0, 0.2, z], [0.0, 0.3, z], [0.0, 0.4, z],      # ring
        [-0.1, 0.1, z], [-0.1, 0.2, z], [-0.1, 0.3, z], [-0.1, 0.4, z],  # pinky
    ], dtype=np.float32)
    base *= scale
    base += np.array(offset, dtype=np.float32)
    return [tuple(p) for p in base]


def test_extract_features_shape():
    feats = extract_features(_make_hand())
    assert feats.shape == (63,)
    assert feats.dtype == np.float32


def test_translation_invariance():
    a = extract_features(_make_hand(offset=(0.0, 0.0, 0.0)))
    b = extract_features(_make_hand(offset=(0.3, -0.2, 0.5)))
    assert np.allclose(a, b, atol=1e-5)


def test_scale_invariance():
    a = extract_features(_make_hand(scale=1.0))
    b = extract_features(_make_hand(scale=2.5))
    assert np.allclose(a, b, atol=1e-5)


def test_orientation_preserved():
    """Thumbs-up and thumbs-down must NOT normalize to the same vector."""
    up = _make_hand()
    # Flip thumb direction (landmarks 1-4) across wrist Y to simulate down.
    down = [tuple(p) for p in np.array(up)]
    for i in [1, 2, 3, 4]:
        x, y, z = down[i]
        down[i] = (x, -y, z)
    a = extract_features(up)
    b = extract_features(down)
    assert not np.allclose(a, b, atol=1e-3)


def test_invalid_landmark_count_raises():
    with pytest.raises(ValueError):
        extract_features([(0, 0, 0)] * 5)


def test_z_ablation_shape():
    feats = extract_features(_make_hand(), include_z=False)
    assert feats.shape == (42,)

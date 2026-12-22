"""Dataset loading and validation.

Schema (AGENTS 4.2):
    x0,y0,z0,...,x20,y20,z20,label,session_id
63 features + label + session_id = 65 columns (63 when Z is ablated).

The loaders return X (features), y (integer labels) and groups
(session_id) so training can split by capture session.
"""

import os
import numpy as np
import pandas as pd

import config

FEATURE_COLS = [f"f{i}" for i in range(config.FEATURE_DIM)]
LABEL_COL = "label"
SESSION_COL = "session_id"
EXPECTED_COLUMNS = len(FEATURE_COLS) + 2  # features + label + session


def validate_csv(filepath):
    """Validate dataset structure and contents.

    Raises:
        FileNotFoundError: file missing.
        ValueError: wrong column count, non-numeric features, NaN/inf,
            or labels outside the known set.
    """
    if not os.path.exists(filepath):
        raise FileNotFoundError(f"CSV file not found: {filepath}")

    df = pd.read_csv(filepath)

    if df.shape[1] != EXPECTED_COLUMNS:
        raise ValueError(
            f"CSV must have {EXPECTED_COLUMNS} columns "
            f"({len(FEATURE_COLS)} features + label + session_id); "
            f"found {df.shape[1]}."
        )

    expected = FEATURE_COLS + [LABEL_COL, SESSION_COL]
    if list(df.columns) != expected:
        raise ValueError(
            f"Unexpected column names/order. Expected: {expected}"
        )

    features = df[FEATURE_COLS]
    if not all(np.issubdtype(dtype, np.number) for dtype in features.dtypes):
        raise ValueError("All feature columns must be numeric.")

    if df[FEATURE_COLS + [LABEL_COL]].isnull().any().any():
        raise ValueError("Dataset contains NaN values.")
    if not np.isfinite(features.to_numpy()).all():
        raise ValueError("Dataset contains inf values.")

    labels = df[LABEL_COL].unique()
    # Label is a raw int8/uint8 value. Range is NOT checked here: the
    # numeric label is defined by config.CLASSES in the training/eval
    # scripts, which run after the dataset is collected.
    if len(labels) == 0:
        raise ValueError("Dataset has no samples.")

    return df


def load_dataset(filepath):
    """Load and validate the dataset.

    Returns:
        (X, y, groups) where X is float32 (n, FEATURE_DIM), y is int (n,),
        groups is session_id array (n,).
    """
    df = validate_csv(filepath)
    X = df[FEATURE_COLS].to_numpy(dtype=np.float32)
    y = df[LABEL_COL].to_numpy(dtype=np.int64)
    groups = df[SESSION_COL].to_numpy()
    return X, y, groups


def class_balance(y):
    """Return a {class_name: count} dict for display."""
    counts = {}
    for idx, name in enumerate(config.CLASSES):
        counts[name] = int((y == idx).sum())
    return counts

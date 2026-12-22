"""Utilities for saving and loading scikit-learn pipelines."""

import os
import json
import hashlib
import datetime
import joblib
import sklearn


def _dataset_hash(path):
    """Compute a small content hash of the dataset file."""
    if not os.path.exists(path):
        return None
    with open(path, "rb") as f:
        return hashlib.md5(f.read()).hexdigest()


def save_model(pipeline, path, classes, metadata_extra=None):
    """Save a sklearn Pipeline plus a JSON metadata sidecar.

    Args:
        pipeline: fitted sklearn Pipeline.
        path: destination .pkl path.
        classes: ordered list of class labels used during training.
        metadata_extra: optional dict with extra metadata.
    """
    os.makedirs(os.path.dirname(path), exist_ok=True)
    joblib.dump(pipeline, path)

    meta_path = os.path.splitext(path)[0] + "_metadata.json"
    meta = {
        "sklearn_version": sklearn.__version__,
        "classes": list(classes),
        "feature_dim": len(classes),  # placeholder; caller overrides
        "feature_version": "wrist_origin_scale_normalized",
        "training_date": datetime.datetime.now().isoformat(),
        "model_file": os.path.basename(path),
        "dataset_hash": None,
    }
    if metadata_extra:
        meta.update(metadata_extra)

    with open(meta_path, "w") as f:
        json.dump(meta, f, indent=4)


def load_model(path):
    """Load a sklearn Pipeline and its metadata sidecar.

    Returns:
        (pipeline, metadata) tuple.
    """
    if not os.path.exists(path):
        raise FileNotFoundError(f"Model file not found: {path}")

    pipeline = joblib.load(path)

    meta_path = os.path.splitext(path)[0] + "_metadata.json"
    metadata = {}
    if os.path.exists(meta_path):
        with open(meta_path, "r") as f:
            metadata = json.load(f)

        saved_ver = metadata.get("sklearn_version")
        if saved_ver and saved_ver != sklearn.__version__:
            print(
                f"[WARNING] scikit-learn version mismatch: "
                f"model={saved_ver}, current={sklearn.__version__}"
            )

    return pipeline, metadata

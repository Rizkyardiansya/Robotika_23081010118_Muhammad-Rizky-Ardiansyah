"""Train SVM and KNN pipelines from the collected dataset.

Splitting is group-aware (GroupShuffleSplit on session_id) per AGENTS 4.2.
With fewer than 3 sessions the evaluation is leakage-prone: the script warns
loudly instead of silently falling back to a random split.

Exits with a clear message when no dataset exists (AGENTS 7).
"""

import os
import sys
import argparse

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import config
from src.model_utils import save_model
from preprocess import load_dataset, class_balance

from sklearn.pipeline import Pipeline
from sklearn.preprocessing import StandardScaler
from sklearn.svm import SVC
from sklearn.neighbors import KNeighborsClassifier
from sklearn.model_selection import GroupShuffleSplit


def make_svm():
    return Pipeline([
        ("scaler", StandardScaler()),
        ("svm", SVC(kernel="rbf", probability=True, C=1.0, gamma="scale")),
    ])


def make_knn():
    return Pipeline([
        ("scaler", StandardScaler()),
        ("knn", KNeighborsClassifier(n_neighbors=5)),
    ])


def split_by_session(X, y, groups, seed):
    """Group-aware train/test split on session_id."""
    splitter = GroupShuffleSplit(n_splits=1, test_size=0.25, random_state=seed)
    train_idx, test_idx = next(splitter.split(X, y, groups))
    return train_idx, test_idx


def main():
    parser = argparse.ArgumentParser(description="Train gesture models.")
    parser.add_argument("--dataset", default=config.DATASET_PATH)
    parser.add_argument("--seed", type=int, default=config.RANDOM_SEED)
    args = parser.parse_args()

    if not os.path.exists(args.dataset):
        print("[ERROR] No dataset found.")
        print(f"        Expected: {args.dataset}")
        print("        Collect data first:  python scripts\\collect_data.py")
        print("        Training NOT run.")
        sys.exit(1)

    X, y, groups = load_dataset(args.dataset)
    n_sessions = len(set(groups))
    print(f"[DATA] samples={len(y)}  features={X.shape[1]}  sessions={n_sessions}")
    print(f"[DATA] class balance: {class_balance(y)}")

    if n_sessions < 3:
        print(
            f"[WARNING] Only {n_sessions} capture session(s) found. "
            "Training/evaluation is leakage-prone with fewer than 3 sessions. "
            "Collect more sessions (one per setup change) before trusting metrics."
        )

    train_idx, test_idx = split_by_session(X, y, groups, args.seed)
    X_train, y_train = X[train_idx], y[train_idx]
    X_test, y_test = X[test_idx], y[test_idx]
    print(f"[SPLIT] train={len(train_idx)}  test={len(test_idx)} (grouped by session_id)")

    print("[TRAIN] SVM...")
    svm_pipeline = make_svm().fit(X_train, y_train)

    print("[TRAIN] KNN...")
    knn_pipeline = make_knn().fit(X_train, y_train)

    save_model(
        svm_pipeline, config.MODEL_SVM_PATH, config.CLASSES,
        metadata_extra={"feature_dim": X.shape[1], "seed": args.seed,
                        "dataset_hash": None, "n_train": len(train_idx)},
    )
    save_model(
        knn_pipeline, config.MODEL_KNN_PATH, config.CLASSES,
        metadata_extra={"feature_dim": X.shape[1], "seed": args.seed,
                        "dataset_hash": None, "n_train": len(train_idx)},
    )
    print(f"[SAVE] {config.MODEL_SVM_PATH}")
    print(f"[SAVE] {config.MODEL_KNN_PATH}")


if __name__ == "__main__":
    main()

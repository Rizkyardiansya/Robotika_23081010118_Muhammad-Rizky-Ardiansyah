"""Evaluate SVM and KNN on a held-out, session-grouped test set.

Metrics come only from real held-out predictions. The split uses the same
group-aware protocol as training (AGENTS 4.2). Writes:
    results/classification_report.txt
    results/model_comparison.txt
    results/confusion_matrix_svm.png
    results/confusion_matrix_knn.png
"""

import os
import sys
import time
import argparse

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import config
from preprocess import load_dataset
from train_model import split_by_session

from sklearn.metrics import (
    accuracy_score, precision_score, recall_score, f1_score,
    classification_report, confusion_matrix,
)

import matplotlib
matplotlib.use("Agg")  # headless-safe
import matplotlib.pyplot as plt


def measure_latency(pipeline, X, repeats=3):
    """Return (mean_ms, p95_ms) per-sample inference latency."""
    for _ in range(repeats):  # warm-up
        pipeline.predict(X[:1])
    samples = []
    for row in X:
        t0 = time.perf_counter()
        pipeline.predict([row])
        samples.append((time.perf_counter() - t0) * 1000.0)
    samples = np.array(samples)
    return float(samples.mean()), float(np.percentile(samples, 95))


def plot_confusion(cm, classes, title, out_path):
    fig, ax = plt.subplots(figsize=(6, 5))
    ax.imshow(cm, cmap="Blues")
    ax.set_title(title)
    ax.set_xlabel("Predicted")
    ax.set_ylabel("True")
    ax.set_xticks(range(len(classes)))
    ax.set_yticks(range(len(classes)))
    ax.set_xticklabels(classes, rotation=45, ha="right")
    ax.set_yticklabels(classes)
    for i in range(len(classes)):
        for j in range(len(classes)):
            ax.text(j, i, cm[i, j], ha="center", va="center", color="black")
    fig.tight_layout()
    fig.savefig(out_path, dpi=120)
    plt.close(fig)


def evaluate(name, pipeline, X_test, y_test):
    y_pred = pipeline.predict(X_test)
    acc = accuracy_score(y_test, y_pred)
    macro_f1 = f1_score(y_test, y_pred, average="macro", zero_division=0)
    report = classification_report(y_test, y_pred,
                                   labels=range(len(config.CLASSES)),
                                   target_names=config.CLASSES,
                                   zero_division=0)
    cm = confusion_matrix(y_test, y_pred, labels=range(len(config.CLASSES)))
    mean_ms, p95_ms = measure_latency(pipeline, X_test)
    return {
        "name": name,
        "accuracy": acc,
        "macro_f1": macro_f1,
        "report": report,
        "cm": cm,
        "latency_mean_ms": mean_ms,
        "latency_p95_ms": p95_ms,
    }


def main():
    parser = argparse.ArgumentParser(description="Evaluate gesture models.")
    parser.add_argument("--dataset", default=config.DATASET_PATH)
    parser.add_argument("--seed", type=int, default=config.RANDOM_SEED)
    args = parser.parse_args()

    if not os.path.exists(args.dataset):
        print("[ERROR] No dataset found. Collect data first: "
              "python scripts\\collect_data.py")
        print("        Evaluation NOT run.")
        sys.exit(1)

    from src.model_utils import load_model

    X, y, groups = load_dataset(args.dataset)
    _, test_idx = split_by_session(X, y, groups, args.seed)
    X_test, y_test = X[test_idx], y[test_idx]
    print(f"[EVAL] held-out test samples={len(y_test)} (grouped by session)")

    svm, _ = load_model(config.MODEL_SVM_PATH)
    knn, _ = load_model(config.MODEL_KNN_PATH)

    results = [evaluate("SVM", svm, X_test, y_test),
               evaluate("KNN", knn, X_test, y_test)]

    os.makedirs(config.RESULTS_DIR, exist_ok=True)

    with open(os.path.join(config.RESULTS_DIR, "classification_report.txt"), "w") as f:
        for r in results:
            f.write(f"=== {r['name']} ===\n")
            f.write(r["report"] + "\n\n")

    plot_confusion(results[0]["cm"], config.CLASSES, "Confusion Matrix - SVM",
                   os.path.join(config.RESULTS_DIR, "confusion_matrix_svm.png"))
    plot_confusion(results[1]["cm"], config.CLASSES, "Confusion Matrix - KNN",
                   os.path.join(config.RESULTS_DIR, "confusion_matrix_knn.png"))

    # Choose best by macro-F1 first, latency as tie-breaker (AGENTS 8).
    results.sort(key=lambda r: (-r["macro_f1"], r["latency_mean_ms"]))
    best = results[0]["name"]

    comparison_path = os.path.join(config.RESULTS_DIR, "model_comparison.txt")
    with open(comparison_path, "w") as f:
        f.write("Model Comparison\n")
        f.write("=" * 50 + "\n")
        f.write(f"seed={args.seed}  test_samples={len(y_test)}\n\n")
        for r in results:
            f.write(f"{r['name']}: accuracy={r['accuracy']:.4f} "
                    f"macro_f1={r['macro_f1']:.4f} "
                    f"latency_mean={r['latency_mean_ms']:.2f}ms "
                    f"latency_p95={r['latency_p95_ms']:.2f}ms\n")
        f.write(f"\nBest model (macro-F1 first, latency tie-breaker): {best}\n")

    print(f"[DONE] Best={best}. See {comparison_path}")


if __name__ == "__main__":
    main()

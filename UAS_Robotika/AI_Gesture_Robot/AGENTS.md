# agent.md — AI Gesture-Controlled Mobile Robot

Operating instructions for the coding agent. Read this file first, every session.

## 1. Source of truth

- `TASK.md` = the requirements (what to build, acceptance criteria, deliverables).
- `README.md` (project plan) = background and rationale.
- This file = how to work, plus decisions that resolve conflicts or gaps between the two.
- If this file contradicts `TASK.md`, **this file wins** (the contradictions are listed in section 4 on purpose). If something else is ambiguous, ask the user instead of guessing.

## 2. Language and style

- Talk to the user in **Indonesian**. Write code, identifiers, comments, docstrings and commit messages in **English**.
- The project `README.md` you generate is written in **Indonesian**, with exact Windows PowerShell commands.
- Python 3.10+ with type hints where practical. Small modules, no god-scripts, no speculative abstractions.
- All tunable values (COM port, baud rate, thresholds, timeouts, camera resolution, gesture→command map) live in `config.py`. Nothing hardcoded elsewhere.

## 3. Working protocol

1. **Inspect first.** List the existing directory, read existing files, preserve useful code, never overwrite unrelated files.
2. **One phase at a time** (Phase 1 → 7 in `TASK.md`). After each phase: check imports, run what can be run, fix errors, report what actually works, then stop and wait for the user's go-ahead before the next phase if the phase needs the user's webcam, data or hardware.
3. **First milestone is webcam hand detection** (open camera, show 21 landmarks, show status, exit cleanly). Do not write training or Arduino code before it works.
4. Keep a running `results/TEST_REPORT.md` that separates four test categories: (a) software simulation, (b) webcam + AI, (c) Arduino communication, (d) physical robot. Only mark a test as passed if it was really executed. A test that needs hardware or the user's webcam is "NOT RUN — requires user", never "passed".
5. At the end, report: final tree, files created/changed, dependencies, commands per phase, tests run + results, known limitations, hardware info still missing.

## 4. Decisions that override or complete TASK.md

These are real conflicts or gaps in the spec. Implement them as written here.

### 4.1 Serial heartbeat vs. "don't resend the same command"

The Arduino watchdog stops the motors if no command arrives within the timeout. If Python sends a command only on change, the robot would stop by itself while the user keeps holding FORWARD.

- Python **re-sends the active command at a fixed heartbeat interval** (default 100 ms), and sends immediately on any change.
- Arduino timeout (default 500 ms) must be **at least 3× the heartbeat interval**.
- Both values in config (Python) / `#define` (Arduino), with a comment that they must stay consistent.
- STOP is sent immediately and is never throttled or debounced.

### 4.2 Dataset CSV needs a session column

Splitting by capture session is required, so the CSV cannot be only 63 features + label.

- Columns: `x0,y0,z0,...,x20,y20,z20,label,session_id`.
- `session_id` is generated per collection run (timestamp) and can be overridden by a CLI argument. Document this as a deliberate deviation from "63 features + 1 label".
- Training/evaluation uses `GroupKFold` / `GroupShuffleSplit` on `session_id`. If fewer than 3 sessions exist, **warn loudly** that the evaluation is leakage-prone and tell the user to collect more sessions. Do not silently fall back to a random split.

### 4.3 Normalization must NOT remove orientation

FORWARD vs BACKWARD (thumb up vs down) is distinguished by hand orientation. So:

- Translate so the wrist (landmark 0) is the origin and divide by a hand-scale value (e.g. wrist→middle-finger MCP distance).
- **Do not rotate-normalize.** Rotation invariance would make thumbs-up and thumbs-down indistinguishable.
- Normalization lives only in `src/feature_extractor.py` (single source of truth), imported by collection, training and inference. Never copy it.
- Decide how to treat Z (it is noisy): keep it as specified (63 features), but make it easy to ablate via config and report the effect in `model_comparison.txt`.

### 4.4 Mirroring and handedness

- A mirrored preview (`cv2.flip`) is for display only. The landmarks used for features must come from a consistent frame orientation between collection and inference. Pick one convention, document it in `config.py`, and use the same code path in both.
- LEFT/RIGHT are defined from the **user's** point of view; verify the label matches what the user sees on the mirrored preview.
- Default to a single hand (`max_num_hands=1`). State in the README which hand the dataset was recorded with; if the user wants both hands, they must collect data for both. Do not claim left-hand support without data.

### 4.5 Rejecting unknown gestures

- The 5-class SVM will confidently misclassify anything else. Use **probability/confidence-based rejection** (`SVC(probability=True)` or a calibrated decision function) plus a configurable threshold.
- Support an **optional sixth class `NONE`** (random hand poses, transitions) in the collector and trainer, controlled by config. Recommend it to the user in the README. When present, `NONE` maps to "no new command".
- The threshold must be chosen from validation data and reported, not guessed.

### 4.6 Model files

- Save the **whole** sklearn `Pipeline` (scaler + classifier) with Joblib to `models/gesture_svm.pkl` and `models/gesture_knn.pkl`.
- Store metadata next to the models (e.g. `models/metadata.json`): scikit-learn version, class order, feature version, training date, dataset hash. On load, warn if the sklearn version differs.
- The real-time app only loads models; it never retrains.

### 4.7 MediaPipe API and dependency versions

- Do not assume which MediaPipe API is available. Check the installed version and use the API it supports (legacy `mp.solutions.hands` or the Tasks `HandLandmarker`, which needs a `.task` model file). Isolate this inside `src/hand_detector.py` so the rest of the code doesn't care.
- Check Python version compatibility with MediaPipe/OpenCV before installing; if the user's Python is too new, say so and recommend a supported version instead of forcing it.
- Pin tested versions in `requirements.txt` only after they were actually installed and imported successfully.

## 5. Safety rules (hard requirements)

- STOP has absolute priority: it bypasses smoothing, debounce, heartbeat throttling and cooldowns.
- Python sends `S` on: hand lost beyond timeout, unknown/low-confidence state beyond timeout, serial error, `Ctrl+C`, window close, `q`/`Esc`, and any unhandled exception (use `try/finally`).
- Arduino starts in STOP state, stops on watchdog timeout, and ignores unknown characters (ignoring ≠ continuing: unknown bytes must not refresh the watchdog).
- The Arduino loop must be **non-blocking** (no `delay()` in the main control path), otherwise STOP and the watchdog are delayed.
- Note: opening the serial port resets an Arduino Uno. After opening, wait ~2 s before sending anything, and make sure motors are off during that reset (pin states at boot depend on the driver wiring — document this).
- Never power motors from Arduino pins; the firmware README section must say a motor driver + separate motor supply with **common ground** is required.
- First physical test: wheels lifted off the ground. Include this in the README safety section.

## 6. Hardware: do not invent

- The motor driver is **unknown**. Do not guess L298N/L293D/TB6612FNG pinouts as if confirmed.
- `arduino/motor_controller.ino` has a clearly marked **hardware abstraction section** at the top: pin definitions, driver type, per-motor direction/PWM/enable functions (`setLeftMotor(int speed)`, `setRightMotor(int speed)` or similar), motor-direction inversion flags, and speed constants.
- Command logic (`processCommand`, watchdog, serial parsing) must not contain driver-specific code.
- Placeholder pin numbers must be obviously placeholders and the sketch must say "NOT VERIFIED FOR PHYSICAL USE until driver + wiring are confirmed". Compile-check it if a toolchain is available; otherwise say it was not compiled.
- Turning (LEFT/RIGHT) uses differential drive; make the turn style (one wheel slower/stopped vs. in-place spin) a configurable constant.
- List in the final report which hardware facts the user still must provide (driver model, pins, motor voltage, direction wiring).

## 7. Honesty rules

- Never fabricate: dataset samples, accuracy numbers, confusion matrices, latency, or physical test results. No synthetic/random "demo" data presented as real data. If a synthetic dataset is needed purely to unit-test code, it must be generated in a test, clearly named as synthetic, kept out of `dataset/`, and never used for the reported metrics.
- If no real dataset exists yet, training/evaluation scripts must exit with a clear message explaining what to collect, and you report "training not run".
- Do not say "the robot works" unless the physical test was run by the user and they reported it. Software-only success is described as software-only.
- Report failures plainly. If something could not be run in your environment (no webcam, no Arduino, no network), say so explicitly.

## 8. Implementation notes

**Data collection (`scripts/collect_data.py`)**

- Keys to choose label (1–5, optionally 0 for NONE), pause/resume, quit; on-screen overlay with current label, paused state and per-class counts.
- Save only frames with a valid detection (21 landmarks). Throttle capture (minimum interval or minimum landmark change between saved samples) to avoid near-duplicate floods. Append to the CSV without rewriting it; create the header if the file is new.
- Add a validation function: column count, no NaN/inf, known labels, class balance report.
- Remind the user (in the README and on screen) to vary distance, angle, position in frame, lighting, and to start a new session for each setup change.

**Training / evaluation**

- SVM: `Pipeline(StandardScaler, SVC(kernel="rbf", probability=True))`, hyperparameters (C, gamma) tuned with group-aware cross-validation. KNN baseline with the same protocol and the same split.
- Metrics from real held-out predictions only: accuracy, per-class precision/recall/F1, macro-F1, confusion matrix PNG, classification report, inference latency (mean/p95 per sample, measured, with the method described).
- Write `results/model_comparison.txt`. Pick the "best" model from measured results (macro-F1 first, latency as tie-breaker) and say how it was chosen.
- Fixed random seeds, with the seed recorded in the results.

**Real-time app (`scripts/robot_controller.py`)**

- Flags/config: `--port`, `--baud`, `--camera`, `--width`, `--height`, `--simulate`, `--model`.
- Smoothing: sliding window + majority vote + minimum consecutive stable frames + confidence threshold, all configurable. A new movement command requires a stable prediction; STOP is exempt.
- Serial I/O must not block the video loop (non-blocking write, or a small worker thread with a thread-safe latest-command slot). Keep it simple.
- Simulation mode: same logic, no serial port; prints/overlays the command that would be sent. Auto-fall back to simulation if the port can't be opened (with a visible warning), never crash.
- Overlay: landmarks, predicted gesture, confidence, current robot command, serial status (CONNECTED / SIMULATION / ERROR), NO HAND / UNKNOWN status, FPS.

**Tests**

- Use `pytest` for pure logic that needs no hardware: normalization properties (translation/scale invariance, orientation preserved), smoothing behavior, timeout → STOP logic, heartbeat timing, config mapping, serial controller against a fake/mock port.
- Keep tests fast and deterministic.

## 9. Definition of done (per phase)

A phase is done only when: code runs without import errors, the phase's acceptance criteria in `TASK.md` are either verified or explicitly marked "needs user's webcam/hardware", the README section for that phase exists, and `TEST_REPORT.md` is updated truthfully.

## 10. Do not

- Do not generate the whole project in one pass.
- Do not duplicate preprocessing, config values, or label maps across files.
- Do not add heavy dependencies (no TensorFlow/PyTorch, no GPU requirement) or deep learning training.
- Do not commit large artifacts without asking; `.gitignore` should cover `.venv/`, `__pycache__/`, and raw/large outputs (decide with the user whether `dataset/` and `models/` are tracked).
- Do not "fix" a failing metric or test by weakening it. Investigate the cause and report.

"""Real-time gesture recognition and robot control.

Loads a trained model (never retrains), runs the webcam loop, applies
temporal smoothing, and sends commands to the Arduino via the heartbeat
serial controller. Falls back to simulation mode when the port cannot
be opened.
"""

import os
import sys
import time
import argparse

import numpy as np
import cv2

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import config
from src.hand_detector import HandDetector
from src.feature_extractor import extract_features
from src.gesture_logic import GestureLogic
from src.serial_controller import SerialController
from src.model_utils import load_model


class RealTimeApp:
    def __init__(self, model_path, simulate=False, port=None, baud=None,
                 camera=None, width=None, height=None):
        self.pipeline, self.metadata = load_model(model_path)
        self.detector = HandDetector()
        self.gesture_logic = GestureLogic()
        self.serial_controller = SerialController(
            port=port, baudrate=baud, simulate=simulate
        )
        self.camera_index = camera if camera is not None else config.CAMERA_INDEX
        self.width = width or config.CAMERA_WIDTH
        self.height = height or config.CAMERA_HEIGHT

    def run(self):
        cap = cv2.VideoCapture(self.camera_index)
        if not cap.isOpened():
            print("[ERROR] Could not open camera.")
            return

        cap.set(cv2.CAP_PROP_FRAME_WIDTH, self.width)
        cap.set(cv2.CAP_PROP_FRAME_HEIGHT, self.height)

        self.serial_controller.start()  # heartbeat thread

        print("[APP] Running. Press q or ESC to exit (STOP is sent first).")

        prev = time.time()
        fps = 0.0

        try:
            while True:
                ret, frame = cap.read()
                if not ret:
                    print("[ERROR] Failed to read frame.")
                    break

                # Landmarks come from the original frame (AGENTS 4.4).
                landmarks = self.detector.detect(frame)
                pred_label, pred_conf = None, 0.0

                if landmarks is not None:
                    features = extract_features(landmarks)
                    classes = self.metadata.get("classes", config.CLASSES)
                    probs = self.pipeline.predict_proba([features])[0]
                    label_idx = int(np.argmax(probs))
                    pred_label = classes[label_idx] if label_idx < len(classes) else None
                    pred_conf = float(probs[label_idx])

                status, command = self.gesture_logic.update(pred_label, pred_conf)

                # Send only on change; heartbeat resends the active command.
                cmd_bytes = config.GESTURE_TO_COMMAND.get(command, config.GESTURE_TO_COMMAND["STOP"])
                if cmd_bytes != self.serial_controller.current_cmd:
                    self.serial_controller.send_command(cmd_bytes)

                # FPS
                now = time.time()
                fps = 0.5 * fps + 0.5 / max(now - prev, 1e-6)
                prev = now

                # Overlay (drawn on original frame, then mirrored for display)
                if landmarks is not None:
                    frame = self.detector.draw_landmarks(frame, landmarks)
                if config.MIRROR_PREVIEW:
                    frame = cv2.flip(frame, 1)

                y = 30
                for text, color in (
                    (f"Gesture: {pred_label or 'NO HAND'} ({pred_conf:.2f})", (0, 255, 0)),
                    (f"Command: {command}", (255, 0, 0)),
                    (f"Status: {status}", (0, 255, 255)),
                    (f"Serial: {self.serial_controller.status}", (255, 255, 0)),
                    (f"FPS: {fps:.1f}", (255, 255, 255)),
                ):
                    cv2.putText(frame, text, (10, y), cv2.FONT_HERSHEY_SIMPLEX,
                                0.65, color, 2)
                    y += 30

                cv2.imshow("AI Gesture Control", frame)
                if cv2.waitKey(1) & 0xFF in (ord('q'), 27):
                    break

        except Exception:
            # Any unhandled exception must still send STOP (AGENTS 5).
            import traceback
            traceback.print_exc()
        finally:
            # try/finally: STOP on Ctrl+C, window close, q/ESC and errors.
            cap.release()
            cv2.destroyAllWindows()
            self.serial_controller.stop()
            print("[APP] Stopped. STOP command sent.")


def main():
    parser = argparse.ArgumentParser(description="Real-time gesture robot control.")
    parser.add_argument("--model", default=config.MODEL_SVM_PATH)
    parser.add_argument("--port", default=None)
    parser.add_argument("--baud", type=int, default=None)
    parser.add_argument("--camera", type=int, default=None)
    parser.add_argument("--width", type=int, default=None)
    parser.add_argument("--height", type=int, default=None)
    parser.add_argument("--simulate", action="store_true")
    args = parser.parse_args()

    app = RealTimeApp(
        model_path=args.model,
        simulate=args.simulate or config.SIMULATE_MODE,
        port=args.port,
        baud=args.baud,
        camera=args.camera,
        width=args.width,
        height=args.height,
    )
    app.run()


if __name__ == "__main__":
    main()

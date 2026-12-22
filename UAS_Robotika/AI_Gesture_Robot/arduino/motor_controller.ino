//======================================================
// AI Gesture Robot — Arduino Motor Controller
// Board: Arduino Uno (or compatible)
//
// HARDWARE: NOT VERIFIED FOR PHYSICAL USE until
// motor driver model, pins, motor voltage and
// direction wiring are confirmed by the user.
//======================================================
//
// HARDWARE ABSTRACTION SECTION (adjust this only)
// -------------------------------------------------
// Driver type: UNKNOWN (placeholder). Possible: L298N / L293D / TB6612FNG.
// Do NOT claim correctness until the real driver is confirmed.
//
// Pin mapping (placeholders — replace with real wiring):
const int LEFT_DIR_A  = 2;   // left motor direction pin A
const int LEFT_DIR_B  = 3;   // left motor direction pin B
const int LEFT_PWM    = 5;   // left motor PWM / enable

const int RIGHT_DIR_A = 6;   // right motor direction pin A
const int RIGHT_DIR_B = 7;   // right motor direction pin B
const int RIGHT_PWM   = 9;   // right motor PWM / enable

// Speed (0-255). Keep conservative until wiring is confirmed.
const int SPEED_FORWARD  = 200;
const int SPEED_BACKWARD = 200;
const int SPEED_TURN     = 150;

// If a motor spins the wrong way after wiring is confirmed,
// flip the corresponding flag (true = invert).
const bool INVERT_LEFT_MOTOR  = false;
const bool INVERT_RIGHT_MOTOR = false;

// Turn style: true = in-place spin (wheels opposite).
// false = pivot turn (one wheel stopped, other moves).
const bool TURN_IN_PLACE = true;

// Watchdog: must be >= 3x Python heartbeat interval.
// Python heartbeat default is 100 ms; watchdog default is 500 ms.
const unsigned long WATCHDOG_TIMEOUT_MS = 500;

// --- End of hardware abstraction section ------------------------------


// Safety note: opening the serial port resets an Arduino Uno.
// After reset the pins above are outputs driven LOW by setup(),
// but the motor driver's boot behavior depends on the wiring.
// Always verify motors stay off at reset before a physical test.
// Never power motors from Arduino pins. Use a separate motor supply
// with common ground.

enum Direction { MOTOR_STOP, MOTOR_FWD, MOTOR_BWD };

unsigned long lastCommandTime = 0;
char lastCommand = 'S';

void setMotor(int dirA, int dirB, int pwmPin, Direction dir, int speed, bool invert) {
  Direction actual = dir;
  if (invert) {
    if (dir == MOTOR_FWD) actual = MOTOR_BWD;
    else if (dir == MOTOR_BWD) actual = MOTOR_FWD;
  }

  if (actual == MOTOR_FWD) {
    digitalWrite(dirA, HIGH);
    digitalWrite(dirB, LOW);
    analogWrite(pwmPin, speed);
  } else if (actual == MOTOR_BWD) {
    digitalWrite(dirA, LOW);
    digitalWrite(dirB, HIGH);
    analogWrite(pwmPin, speed);
  } else {
    digitalWrite(dirA, LOW);
    digitalWrite(dirB, LOW);
    analogWrite(pwmPin, 0);
  }
}

void setLeftMotor(Direction dir, int speed) {
  setMotor(LEFT_DIR_A, LEFT_DIR_B, LEFT_PWM, dir, speed, INVERT_LEFT_MOTOR);
}

void setRightMotor(Direction dir, int speed) {
  setMotor(RIGHT_DIR_A, RIGHT_DIR_B, RIGHT_PWM, dir, speed, INVERT_RIGHT_MOTOR);
}

// --- Command actions (use only the motor abstraction above) ------------

void moveForward() {
  setLeftMotor(MOTOR_FWD, SPEED_FORWARD);
  setRightMotor(MOTOR_FWD, SPEED_FORWARD);
}

void moveBackward() {
  setLeftMotor(MOTOR_BWD, SPEED_BACKWARD);
  setRightMotor(MOTOR_BWD, SPEED_BACKWARD);
}

void turnLeft() {
  if (TURN_IN_PLACE) {
    // Spin in place: left backward, right forward.
    setLeftMotor(MOTOR_BWD, SPEED_TURN);
    setRightMotor(MOTOR_FWD, SPEED_TURN);
  } else {
    // Pivot: left stopped, right forward.
    setLeftMotor(MOTOR_STOP, 0);
    setRightMotor(MOTOR_FWD, SPEED_TURN);
  }
}

void turnRight() {
  if (TURN_IN_PLACE) {
    setLeftMotor(MOTOR_FWD, SPEED_TURN);
    setRightMotor(MOTOR_BWD, SPEED_TURN);
  } else {
    setLeftMotor(MOTOR_FWD, SPEED_TURN);
    setRightMotor(MOTOR_STOP, 0);
  }
}

void stopMotors() {
  setLeftMotor(MOTOR_STOP, 0);
  setRightMotor(MOTOR_STOP, 0);
}

// --- Command processing ------------------------------------------------

void processCommand(char command) {
  // STOP is handled immediately and always takes priority.
  switch (command) {
    case 'F':
    case '1':
      moveForward();
      break;
    case 'B':
    case '4':
      moveBackward();
      break;
    case 'L':
    case '2':
      turnLeft();
      break;
    case 'R':
    case '3':
      turnRight();
      break;
    case 'S':
    case '0':
      stopMotors();
      break;
    default:
      // Unknown byte: ignore. Do NOT refresh the watchdog.
      return;
  }
  lastCommand = command;
  lastCommandTime = millis();
}

void checkWatchdog() {
  unsigned long now = millis();
  if (now - lastCommandTime > WATCHDOG_TIMEOUT_MS) {
    stopMotors();
    lastCommand = 'S';
    // Do not refresh lastCommandTime continuously; STOP is already active.
    // We keep lastCommandTime unchanged so we don't "re-arm" on noise.
  }
}

// --- Arduino entry points ----------------------------------------------

void setup() {
  Serial.begin(115200);

  pinMode(LEFT_DIR_A, OUTPUT);
  pinMode(LEFT_DIR_B, OUTPUT);
  pinMode(LEFT_PWM, OUTPUT);
  pinMode(RIGHT_DIR_A, OUTPUT);
  pinMode(RIGHT_DIR_B, OUTPUT);
  pinMode(RIGHT_PWM, OUTPUT);

  stopMotors();
  lastCommandTime = millis();
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = (char)Serial.read();
    processCommand(cmd);
  }
  checkWatchdog();
  // No delay() in the control path: STOP and watchdog stay responsive.
}

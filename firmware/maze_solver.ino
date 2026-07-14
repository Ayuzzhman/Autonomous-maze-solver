/*
  =====================================================================
  Autonomous Maze-Solving Robot — LSRB (Left-Hand Wall Follower)
  =====================================================================
  Hardware: Arduino Uno, L298N Driver, 2x DC Motors, 3x HC-SR04
  Sensors : Left  -> Trig A0 / Echo A1
            Right -> Trig A2 / Echo A3
            Front -> Trig A4 / Echo A5
  =====================================================================
*/

// ---------------------- PIN DEFINITIONS ----------------------------

// Ultrasonic sensors
const int TRIG_LEFT  = A0;
const int ECHO_LEFT  = A1;
const int TRIG_RIGHT = A2;
const int ECHO_RIGHT = A3;
const int TRIG_FRONT = A4;
const int ECHO_FRONT = A5;

// L298N Motor Driver — Left Motor
const int ENA = 9;   // PWM speed - left
const int IN1 = 8;
const int IN2 = 7;

// L298N Motor Driver — Right Motor
const int ENB = 10;  // PWM speed - right
const int IN3 = 12;
const int IN4 = 13;

// ---------------------- TUNABLE CONSTANTS ---------------------------

// Distance thresholds (cm) — tune to your maze corridor width
const int WALL_THRESHOLD_SIDE  = 15;  // "open" if side distance > this
const int WALL_THRESHOLD_FRONT = 12;  // "open" if front distance > this

// Base drive speed (0-255 PWM)
const int BASE_SPEED = 160;

// --- Open-loop torque balance trims ---
// Positive trim increases that motor's effective speed.
// Tune these so the robot drives straight with no wall correction.
const int LEFT_MOTOR_TRIM  = 0;   // e.g. +8 if left motor is weaker
const int RIGHT_MOTOR_TRIM = 0;   // e.g. +8 if right motor is weaker

// Turn timing (ms) — calibrate for your chassis/wheel torque
const int TURN_90_TIME  = 380;
const int TURN_180_TIME = 760;
const int FORWARD_STEP_TIME = 300;

// Sensor filtering
const int SENSOR_SAMPLES = 3;
const unsigned long ECHO_TIMEOUT_US = 25000UL; // ~4m max range timeout
const int NO_ECHO_FALLBACK_CM = 5;             // treat missing echo as "wall very close" (safe default)

// ---------------------- SETUP ----------------------------------------

void setup() {
  Serial.begin(9600);

  pinMode(TRIG_LEFT, OUTPUT);
  pinMode(ECHO_LEFT, INPUT);
  pinMode(TRIG_RIGHT, OUTPUT);
  pinMode(ECHO_RIGHT, INPUT);
  pinMode(TRIG_FRONT, OUTPUT);
  pinMode(ECHO_FRONT, INPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopMotors();
  delay(1000); // settle time before the robot starts moving
}

// ---------------------- MAIN LOOP -------------------------------------

void loop() {
  int distLeft  = getFilteredDistance(TRIG_LEFT, ECHO_LEFT);
  int distFront = getFilteredDistance(TRIG_FRONT, ECHO_FRONT);
  int distRight = getFilteredDistance(TRIG_RIGHT, ECHO_RIGHT);

  Serial.print("L:"); Serial.print(distLeft);
  Serial.print("  F:"); Serial.print(distFront);
  Serial.print("  R:"); Serial.println(distRight);

  // ---- LSRB decision priority ----
  if (distLeft > WALL_THRESHOLD_SIDE) {
    // L: Left is open -> turn left, then advance into the new corridor
    turnLeft90();
    moveForwardStep();
  }
  else if (distFront > WALL_THRESHOLD_FRONT) {
    // S: Left blocked, front open -> go straight
    moveForwardStep();
  }
  else if (distRight > WALL_THRESHOLD_SIDE) {
    // R: Left & front blocked, right open -> turn right
    turnRight90();
    moveForwardStep();
  }
  else {
    // B: Dead end, all sides blocked -> turn around
    turn180();
  }
}

// ================== SENSOR FUNCTIONS ==================================

// Single raw ultrasonic reading in cm. Returns -1 on timeout.
long getRawDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, ECHO_TIMEOUT_US);

  if (duration == 0) {
    return -1; // no echo received within timeout
  }

  // Speed of sound ~0.0343 cm/us, round trip -> divide by 2
  long distanceCM = (long)(duration * 0.0343 / 2.0);
  return distanceCM;
}

// Takes multiple samples and applies a median filter to reject noise spikes.
int getFilteredDistance(int trigPin, int echoPin) {
  long samples[SENSOR_SAMPLES];
  int validCount = 0;

  for (int i = 0; i < SENSOR_SAMPLES; i++) {
    long d = getRawDistance(trigPin, echoPin);
    if (d < 0) {
      samples[i] = NO_ECHO_FALLBACK_CM; // fail-safe: assume close wall
    } else {
      samples[i] = d;
    }
    validCount++;
    delay(5); // brief spacing to avoid cross-sensor echo interference
  }

  // Simple insertion sort (fine for 3 elements) then take the median
  for (int i = 1; i < validCount; i++) {
    long key = samples[i];
    int j = i - 1;
    while (j >= 0 && samples[j] > key) {
      samples[j + 1] = samples[j];
      j--;
    }
    samples[j + 1] = key;
  }

  return (int)samples[validCount / 2]; // median value
}

// ================== MOTOR FUNCTIONS ====================================

void setLeftMotor(int speed, bool forward) {
  speed = constrain(speed + LEFT_MOTOR_TRIM, 0, 255);
  digitalWrite(IN1, forward ? HIGH : LOW);
  digitalWrite(IN2, forward ? LOW  : HIGH);
  analogWrite(ENA, speed);
}

void setRightMotor(int speed, bool forward) {
  speed = constrain(speed + RIGHT_MOTOR_TRIM, 0, 255);
  digitalWrite(IN3, forward ? HIGH : LOW);
  digitalWrite(IN4, forward ? LOW  : HIGH);
  analogWrite(ENB, speed);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void moveForwardStep() {
  setLeftMotor(BASE_SPEED, true);
  setRightMotor(BASE_SPEED, true);
  delay(FORWARD_STEP_TIME);
  stopMotors();
  delay(50); // brief settle before next sensor read
}

void turnLeft90() {
  // Pivot turn: left wheel reverse, right wheel forward
  setLeftMotor(BASE_SPEED, false);
  setRightMotor(BASE_SPEED, true);
  delay(TURN_90_TIME);
  stopMotors();
  delay(50);
}

void turnRight90() {
  // Pivot turn: left wheel forward, right wheel reverse
  setLeftMotor(BASE_SPEED, true);
  setRightMotor(BASE_SPEED, false);
  delay(TURN_90_TIME);
  stopMotors();
  delay(50);
}

void turn180() {
  setLeftMotor(BASE_SPEED, false);
  setRightMotor(BASE_SPEED, true);
  delay(TURN_180_TIME);
  stopMotors();
  delay(50);
}
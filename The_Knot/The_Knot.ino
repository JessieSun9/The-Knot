#include <DFRobot_Heartrate.h>
#include <math.h>

const int PULSE_PIN = 6;
const int PRESSURE_PIN = A0;
const int CHEST_MOTOR_PIN = 5;
const int POCKET_MOTOR_PIN = 3;

DFRobot_Heartrate pulseSensor(DIGITAL_MODE);

const int BASELINE_BPM = 75;
const int HEART_RATE_INCREASE = 15;

const int PRESSURE_THRESHOLD = 1022;
const bool PRESSURE_HIGH_WHEN_PRESENT = false;

const int CHEST_MAX_PWM = 110;
const int POCKET_PWM = 200;

const unsigned long HIGH_HR_TIME = 5000;
const unsigned long PRESSURE_STABLE_TIME = 100;
const unsigned long FEEDBACK_DURATION = 300000UL;
const unsigned long COOLDOWN_TIME = 60000;
const unsigned long BPM_TIMEOUT = 5000;

int currentBPM = 0;
int pressureValue = 0;

bool phonePresent = false;
bool phoneStateKnown = false;
bool pressureCandidate = false;
bool pressureInitialized = false;

bool heartRateHigh = false;
bool highEpisodeTriggered = false;
bool feedbackActive = false;
bool hasCompletedFeedback = false;

bool pocketWasPresent = false;
bool systemPaused = false;

unsigned long pocketStart = 0;
unsigned long highHRStart = 0;
unsigned long pressureChangeTime = 0;
unsigned long feedbackStart = 0;
unsigned long lastFeedbackEnd = 0;
unsigned long lastValidBPMTime = 0;
unsigned long lastPressureRead = 0;
unsigned long lastStatusPrint = 0;

char testMode = '0';
unsigned long testStart = 0;


// Stop both motors

void stopMotors() {
  analogWrite(CHEST_MOTOR_PIN, 0);
  analogWrite(POCKET_MOTOR_PIN, 0);
}


// C6: Smooth Box Breathing
// Inhale: 4 seconds
// Hold: 4 seconds
// Exhale: 4 seconds
// Hold: 4 seconds

float oceanWave(float t) {

  t = fmod(t, 16.0);

  // Inhale: smooth increase
  // 0s - 4s

  if (t < 4.0) {
    return sin(PI * t / 8.0);
  }

  // First hold: steady vibration
  // 4s - 8s

  if (t < 8.0) {
    return 1.0;
  }

  // Exhale: faster decrease followed
  // by a gradually slower decrease
  // 8s - 12s

  if (t < 12.0) {

    float progress = (t - 8.0) / 4.0;

    return pow(1.0 - progress, 2.0);
  }

  // Second hold: complete silence
  // 12s - 16s

  return 0.0;
}


// P2: Double Pulse
// 200ms ON
// 200ms OFF
// 200ms ON
// 1400ms OFF

int pocketPulse(unsigned long elapsed) {

  unsigned long phase = elapsed % 2000;

  if (phase < 200) {
    return POCKET_PWM;
  }

  if (phase >= 400 && phase < 600) {
    return POCKET_PWM;
  }

  return 0;
}


// Read heart rate sensor

void readPulseSensor() {

  pulseSensor.getValue(PULSE_PIN);

  int bpm = pulseSensor.getRate();

  if (bpm >= 45 && bpm <= 180) {

    currentBPM = bpm;
    lastValidBPMTime = millis();
  }

  if (millis() - lastValidBPMTime > BPM_TIMEOUT) {

    currentBPM = 0;
  }
}


// Read pressure sensor

void readPressureSensor() {

  unsigned long now = millis();

  if (now - lastPressureRead < 50) {
    return;
  }

  lastPressureRead = now;

  pressureValue = analogRead(PRESSURE_PIN);

  bool detected;

  if (PRESSURE_HIGH_WHEN_PRESENT) {

    detected = pressureValue >= PRESSURE_THRESHOLD;

  } else {

    detected = pressureValue <= PRESSURE_THRESHOLD;
  }

  if (!pressureInitialized ||
      detected != pressureCandidate) {

    pressureCandidate = detected;
    pressureChangeTime = now;
    pressureInitialized = true;
  }

  if (now - pressureChangeTime >= PRESSURE_STABLE_TIME) {

    phonePresent = pressureCandidate;
    phoneStateKnown = true;
  }
}


// Check elevated heart rate

void checkHeartRate() {

  int threshold = BASELINE_BPM + HEART_RATE_INCREASE;

  if (currentBPM >= threshold) {

    if (!heartRateHigh) {

      heartRateHigh = true;
      highHRStart = millis();
    }

  } else {

    heartRateHigh = false;
    highEpisodeTriggered = false;
    highHRStart = 0;
  }
}


// Start chest feedback

void startFeedback() {

  testMode = '0';
  systemPaused = false;

  feedbackActive = true;
  feedbackStart = millis();

  highEpisodeTriggered = true;

  Serial.println("Chest feedback started");
}


// End chest feedback

void endFeedback() {

  feedbackActive = false;

  lastFeedbackEnd = millis();
  hasCompletedFeedback = true;

  analogWrite(CHEST_MOTOR_PIN, 0);

  Serial.println("Chest feedback stopped");
}


// Automatic heart rate trigger

void checkFeedbackTrigger() {

  if (systemPaused ||
      feedbackActive ||
      testMode != '0') {
    return;
  }

  if (highEpisodeTriggered) {
    return;
  }

  if (hasCompletedFeedback &&
      millis() - lastFeedbackEnd < COOLDOWN_TIME) {
    return;
  }

  if (heartRateHigh &&
      millis() - highHRStart >= HIGH_HR_TIME) {

    startFeedback();
  }
}


// Chest motor control

void updateChestMotor() {

  if (!feedbackActive) {

    analogWrite(CHEST_MOTOR_PIN, 0);
    return;
  }

  unsigned long elapsed = millis() - feedbackStart;

  if (elapsed >= FEEDBACK_DURATION) {

    endFeedback();
    return;
  }

  float seconds = elapsed / 1000.0;

  int chestPWM =
    (int)(oceanWave(seconds) * CHEST_MAX_PWM);

  analogWrite(CHEST_MOTOR_PIN, chestPWM);
}


// Independent pocket motor control

void updatePocketMotor() {

  if (phoneStateKnown && phonePresent) {

    if (!pocketWasPresent) {

      pocketStart = millis();
      pocketWasPresent = true;

      Serial.println("Phone detected");
    }

    analogWrite(
      POCKET_MOTOR_PIN,
      pocketPulse(millis() - pocketStart)
    );

  } else {

    analogWrite(POCKET_MOTOR_PIN, 0);

    if (pocketWasPresent) {

      Serial.println("Phone removed");
    }

    pocketWasPresent = false;
  }
}


// Update both haptic outputs

void updateFeedback() {

  if (systemPaused) {

    stopMotors();

    pocketWasPresent = false;

    return;
  }

  updateChestMotor();
  updatePocketMotor();
}


// Print system status

void printStatus() {

  Serial.print("BPM: ");
  Serial.print(currentBPM);

  Serial.print(" | Pressure: ");
  Serial.print(pressureValue);

  Serial.print(" | Phone: ");

  if (!phoneStateKnown) {

    Serial.print("UNKNOWN");

  } else if (phonePresent) {

    Serial.print("PRESENT");

  } else {

    Serial.print("ABSENT");
  }

  Serial.print(" | HR High: ");

  Serial.print(heartRateHigh ? "YES" : "NO");

  Serial.print(" | Chest: ");

  Serial.print(feedbackActive ? "ACTIVE" : "OFF");

  Serial.print(" | Pocket: ");

  Serial.print(
    phoneStateKnown &&
    phonePresent &&
    !systemPaused &&
    testMode == '0'
    ? "ACTIVE" : "OFF"
  );

  Serial.print(" | System: ");

  Serial.println(systemPaused ? "PAUSED" : "RUNNING");
}


// Manual motor tests

void updateTest() {

  unsigned long elapsed = millis() - testStart;

  // Chest: two complete 16-second cycles

  if (testMode == 'c') {

    if (elapsed >= 32000UL) {

      testMode = '0';

      stopMotors();

      Serial.println("Chest test finished");

      return;
    }

    float seconds = elapsed / 1000.0;

    int pwm =
      (int)(oceanWave(seconds) * CHEST_MAX_PWM);

    analogWrite(CHEST_MOTOR_PIN, pwm);
    analogWrite(POCKET_MOTOR_PIN, 0);
  }

  // Pocket: double pulse test

  else if (testMode == 'p') {

    if (elapsed >= 10000UL) {

      testMode = '0';

      stopMotors();

      Serial.println("Pocket test finished");

      return;
    }

    analogWrite(CHEST_MOTOR_PIN, 0);

    analogWrite(
      POCKET_MOTOR_PIN,
      pocketPulse(elapsed)
    );
  }
}


// Serial commands

void handleSerial() {

  while (Serial.available() > 0) {

    char command = Serial.read();

    if (command == 't') {

      startFeedback();
    }

    else if (command == 'c') {

      if (feedbackActive) {
        endFeedback();
      }

      stopMotors();

      systemPaused = false;
      pocketWasPresent = false;

      testMode = 'c';
      testStart = millis();

      Serial.println("Testing C6 Smooth Box Breathing");
    }

    else if (command == 'p') {

      if (feedbackActive) {
        endFeedback();
      }

      stopMotors();

      systemPaused = false;
      pocketWasPresent = false;

      testMode = 'p';
      testStart = millis();

      Serial.println("Testing P2 Double Pulse");
    }

    else if (command == 's') {

      printStatus();
    }

    else if (command == '0') {

      testMode = '0';
      systemPaused = true;
      pocketWasPresent = false;

      endFeedback();
      stopMotors();

      highEpisodeTriggered = heartRateHigh;

      Serial.println("System paused");
    }

    else if (command == 'r') {

      systemPaused = false;

      testMode = '0';

      pocketWasPresent = false;

      Serial.println("Automatic mode resumed");
    }
  }
}


// Setup

void setup() {

  pinMode(PULSE_PIN, INPUT);
  pinMode(PRESSURE_PIN, INPUT);

  pinMode(CHEST_MOTOR_PIN, OUTPUT);
  pinMode(POCKET_MOTOR_PIN, OUTPUT);

  Serial.begin(9600);

  stopMotors();

  Serial.println("THE KNOT - Haptic Feedback System");

  Serial.println("Pulse sensor: D6");
  Serial.println("Pressure sensor: A0");
  Serial.println("Chest motor: D5");
  Serial.println("Pocket motor: D3");

  Serial.println("Chest: C6 Smooth Box Breathing");
  Serial.println("Breathing rhythm: 4-4-4-4");
  Serial.println("Chest feedback: 5 minutes");

  Serial.println("Pocket: P2 Double Pulse");
  Serial.println("Pressure threshold: 1022");

  Serial.println("t: Start chest feedback");
  Serial.println("c: Test chest motor");
  Serial.println("p: Test pocket motor");
  Serial.println("s: Show sensor status");
  Serial.println("0: Pause all motors");
  Serial.println("r: Resume automatic mode");
}


// Main loop

void loop() {

  readPulseSensor();
  readPressureSensor();
  checkHeartRate();
  handleSerial();

  if (testMode != '0') {

    updateTest();

  } else {

    checkFeedbackTrigger();
    updateFeedback();
  }

  if (millis() - lastStatusPrint >= 1000) {

    lastStatusPrint = millis();

    printStatus();
  }
}

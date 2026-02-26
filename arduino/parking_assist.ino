/*
  Arduino Ultrasonic Parking Assist
  - Uses HC-SR04 ultrasonic sensor
  - Turns on buzzer and LED when distance is below a threshold
  - Prints distance over Serial for debugging / plotting
*/

// ---------------- Pin configuration ----------------
// Adjust these to match your wiring. Common alternatives:
//   TRIG/ECHO: 2&3, 10&11, or 12&13. LED/Buzzer: any digital pin (3,5,6,9,10,11 for PWM).
const int TRIG_PIN   = 9;   // HC-SR04 TRIG
const int ECHO_PIN   = 8;   // HC-SR04 ECHO
const int LED_PIN    = 3;   // Warning LED (with resistor)
const int BUZZER_PIN = 4;   // Piezo buzzer (or second LED)

// ---------------- Parameters ----------------
const long STOP_THRESHOLD_CM = 25;   // Below this, turn on buzzer/LED (cm)

// Proportional beeping: closer = faster beeps. Interval (ms) from min to threshold.
const long BEEP_INTERVAL_MIN_MS = 150;  // at closest (e.g. 5 cm)
const long BEEP_INTERVAL_MAX_MS = 500;  // at threshold
const int  BEEP_ON_MS           = 50;   // buzzer on-time per beep (ms)

// Measurement timing
const unsigned long MEASUREMENT_INTERVAL_MS = 100; // 10 Hz update

// If you don't have hardware connected yet, you can
// enable SIMULATION_MODE to generate fake distances
// over Serial so you can test the Python plotting script.
const bool SIMULATION_MODE = false;

unsigned long lastMeasurementTime = 0;
unsigned long warningStartTime     = 0;
bool prevWarningActive            = false;

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.begin(9600);
  // Small delay to let Serial and sensor settle
  delay(500);
}

// Perform one ultrasonic distance measurement in centimeters
long measureDistanceCm() {
  // Ensure trigger is low
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  // 10 µs trigger pulse
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure echo pulse width in microseconds
  long duration = pulseIn(ECHO_PIN, HIGH, 30000UL); // 30 ms timeout (~5 m)

  if (duration == 0) {
    // No echo detected within timeout
    return -1;
  }

  // Speed of sound ~343 m/s
  // Distance (cm) = (duration(us) / 2) * 0.0343
  long distanceCm = (duration / 2.0) * 0.0343;
  return distanceCm;
}

// Very simple simulator to generate a "car approaching a wall" pattern
long simulatedDistanceCm() {
  static long d = 150;      // start far away
  static int step = -3;     // getting closer

  d += step;
  if (d < 5) {
    step = +3; // start going away
  } else if (d > 150) {
    step = -3; // start approaching again
  }
  return d;
}

void loop() {
  unsigned long now = millis();
  if (now - lastMeasurementTime < MEASUREMENT_INTERVAL_MS) {
    return;
  }
  lastMeasurementTime = now;

  long distanceCm;
  if (SIMULATION_MODE) {
    distanceCm = simulatedDistanceCm();
  } else {
    distanceCm = measureDistanceCm();
  }

  // Control outputs based on distance
  bool warningActive = false;

  if (distanceCm > 0 && distanceCm <= STOP_THRESHOLD_CM) {
    warningActive = true;
  }

  digitalWrite(LED_PIN, warningActive ? HIGH : LOW);

  // Proportional beeping: closer = faster beeps (non-blocking)
  if (warningActive) {
    if (!prevWarningActive) warningStartTime = now;
    long d = (distanceCm < 5) ? 5 : distanceCm;
    long beepIntervalMs = map(d, 5, STOP_THRESHOLD_CM, BEEP_INTERVAL_MIN_MS, BEEP_INTERVAL_MAX_MS);
    unsigned long phase = (now - warningStartTime) % (unsigned long)beepIntervalMs;
    digitalWrite(BUZZER_PIN, (phase < (unsigned long)BEEP_ON_MS) ? HIGH : LOW);
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }
  prevWarningActive = warningActive;

  // Print to Serial in a simple "distance_cm:<value>" format
  if (distanceCm < 0) {
    Serial.println("distance_cm:-1"); // -1 means invalid / out of range
  } else {
    Serial.print("distance_cm:");
    Serial.println(distanceCm);
  }
}


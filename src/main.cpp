#include <Arduino.h>
#include <Servo.h>

// Two-Wheel Mobility Test for Continuous Servos (Left Pin 7, Right Pin 8)
// This test focuses on Forward, Backward, and Right Pivot movements.
// Speed trims have been applied to the Right Wheel constants (R_) to achieve straight driving.

// --- Pin Definitions ---
const int PIN_L = 7; // Left Wheel
const int PIN_R = 8; // Right Wheel

// Water Pump Control Pins (for motor driver like TA6586)
const int PUMP_FORWARDS_PIN = 9;  // Input to drive the pump "forwards" (pumps water out)
const int PUMP_BACKWARDS_PIN = 11; // Input for "backwards" direction (kept LOW for one direction)

// --- Servo Objects ---
Servo servoL; // Left Wheel Servo
Servo servoR; // Right Wheel Servo

// --- Movement Constants ---
const int STOP = 90;

// FORWARD & BACKWARD DEFINITIONS:
// Left Wheel speeds are set normally.
const int L_FULL_FORWARD = 170;
const int L_SLOW_FORWARD = 130;
const int L_BACKWARD = 10;

// Right Wheel speeds are "trimmed" (moved closer to 90) to slow them down slightly.
const int R_FULL_FORWARD = 20;
const int R_SLOW_FORWARD = 60;
const int R_BACKWARD = 160; // Right Wheel Backward Rotation (Adjusted from 170 to 160)

// --- Speed Calibration (in cm/s) ---
// Calibrate these values by measuring actual robot speed:
// 1. Mark start position
// 2. Run robot for 5 seconds
// 3. Measure distance traveled
// 4. Calculate: speed = distance / time
const float SPEED_SLOW_FORWARD_CM_S = 10.0;  // cm/s at slow forward speed (calibrate this)
const float SPEED_BACKWARD_CM_S = 15.0;     // cm/s at backward speed (calibrate this)
const float SPEED_PIVOT_DEG_S = 90.0;       // degrees/second for pivot (calibrate this)

// --- Distance Constants (in cm) ---
const float FIRST_FORWARD_DISTANCE_CM = 100.0;  // Initial forward distance (cm)
const float SECOND_FORWARD_DISTANCE_CM = 20.0;   // Forward distance after pivot (cm)
const float PIVOT_ANGLE_DEG = 90.0;              // Angle to pivot right (degrees)

// --- Water Pump Timing Constants ---
const int PUMP_DURATION_MS = 3000;  // Duration to pump water (3 seconds)
const int PRE_PUMP_DELAY_MS = 3000; // Delay before starting pump (3 seconds)

// --- Timing Constants ---
const int PAUSE_TIME_MS = 1000; // Pause time between movements (1 second)

// --- Core Movement Functions ---

/**
 * Calculates time in milliseconds needed to travel a given distance at a given speed.
 * @param distance_cm Distance to travel in centimeters
 * @param speed_cm_s Speed in centimeters per second
 * @return Time in milliseconds
 */
unsigned long calculateTimeMs(float distance_cm, float speed_cm_s) {
  if (speed_cm_s <= 0) return 0;
  return (unsigned long)((distance_cm / speed_cm_s) * 1000.0);
}

/**
 * Calculates time in milliseconds needed to pivot a given angle at a given angular speed.
 * @param angle_deg Angle to pivot in degrees
 * @param speed_deg_s Angular speed in degrees per second
 * @return Time in milliseconds
 */
unsigned long calculatePivotTimeMs(float angle_deg, float speed_deg_s) {
  if (speed_deg_s <= 0) return 0;
  return (unsigned long)((angle_deg / speed_deg_s) * 1000.0);
}

/**
 * Commands both motors to move straight forward (at SLOWER speed).
 */
void moveForward() {
  servoL.write(L_SLOW_FORWARD); // Left: 130 (Faster)
  servoR.write(R_SLOW_FORWARD); // Right: 60 (Slower, for straight line)
  Serial.println("ACTION: Moving Forward (Slow Speed, Right Wheel Trimmed).");
}

/**
 * Commands both motors to move straight backward (at FULL speed).
 */
void moveBackward() {
  servoL.write(L_BACKWARD);
  servoR.write(R_BACKWARD); // Right: 160 (Slower, for straight line)
  Serial.println("ACTION: Moving Backward (Full Speed, Right Wheel Trimmed).");
}

/**
 * Pivots the robot on the Right Wheel (at FULL speed).
 * Left Wheel moves forward, Right Wheel stops (STOP).
 */
void pivotRight() {
  servoL.write(L_FULL_FORWARD);
  servoR.write(STOP); 
  Serial.println("ACTION: Pivoting Right (Left Wheel Active).");
}

/**
 * Stops both servo motors.
 */
void stopMotors() {
  servoL.write(STOP);
  servoR.write(STOP);
  Serial.println("ACTION: Stopping Motors.");
}

/**
 * Starts the water pump (pumps water out).
 */
void startPump() {
  digitalWrite(PUMP_FORWARDS_PIN, HIGH);
  digitalWrite(PUMP_BACKWARDS_PIN, LOW);
  Serial.println("ACTION: Water pump started.");
}

/**
 * Stops the water pump.
 */
void stopPump() {
  digitalWrite(PUMP_FORWARDS_PIN, LOW);
  digitalWrite(PUMP_BACKWARDS_PIN, LOW);
  Serial.println("ACTION: Water pump stopped.");
}

void setup() {
  Serial.begin(9600);
  Serial.println("--- Dewbot Hardware Control Started ---");
  Serial.println("Motors: L=Pin7, R=Pin8 | Pump: Fwd=Pin9, Bwd=Pin11");

  // 1. Attach Servos to Pins
  servoL.attach(PIN_L);
  servoR.attach(PIN_R);
  
  // 2. Initialize Motors to STOP
  stopMotors(); 
  Serial.println("Servos attached and initialized to STOP.");
  
  // 3. Initialize Water Pump Control Pins
  pinMode(PUMP_FORWARDS_PIN, OUTPUT);
  pinMode(PUMP_BACKWARDS_PIN, OUTPUT);
  stopPump(); // Ensure pump is off initially
  Serial.println("Water pump control initialized and stopped.");
  
  delay(PAUSE_TIME_MS);
}

void loop() {
  // --- Navigation and Water Pump Sequence ---
  
  Serial.println("\n=== Starting Navigation Sequence ===");

  // 1. Move Forward 100cm
  unsigned long firstForwardTime = calculateTimeMs(FIRST_FORWARD_DISTANCE_CM, SPEED_SLOW_FORWARD_CM_S);
  moveForward();
  Serial.print("-> Step 1: Driving Forward ");
  Serial.print(FIRST_FORWARD_DISTANCE_CM);
  Serial.print(" cm (estimated ");
  Serial.print(firstForwardTime / 1000.0);
  Serial.println(" seconds).");
  delay(firstForwardTime);
  stopMotors();
  delay(PAUSE_TIME_MS);

  // 2. Pivot Right 90 degrees
  unsigned long pivotTime = calculatePivotTimeMs(PIVOT_ANGLE_DEG, SPEED_PIVOT_DEG_S);
  pivotRight();
  Serial.print("-> Step 2: Pivoting Right ");
  Serial.print(PIVOT_ANGLE_DEG);
  Serial.print(" degrees (estimated ");
  Serial.print(pivotTime / 1000.0);
  Serial.println(" seconds).");
  delay(pivotTime);
  stopMotors();
  delay(PAUSE_TIME_MS);

  // 3. Move Forward 20cm
  unsigned long secondForwardTime = calculateTimeMs(SECOND_FORWARD_DISTANCE_CM, SPEED_SLOW_FORWARD_CM_S);
  moveForward();
  Serial.print("-> Step 3: Driving Forward ");
  Serial.print(SECOND_FORWARD_DISTANCE_CM);
  Serial.print(" cm (estimated ");
  Serial.print(secondForwardTime / 1000.0);
  Serial.println(" seconds).");
  delay(secondForwardTime);
  stopMotors();
  delay(PAUSE_TIME_MS);

  // 4. Wait before pumping (3 seconds)
  Serial.print("-> Step 4: Waiting ");
  Serial.print(PRE_PUMP_DELAY_MS / 1000);
  Serial.println(" seconds before pumping...");
  delay(PRE_PUMP_DELAY_MS);

  // 5. Pump water for 5 seconds
  Serial.print("-> Step 5: Pumping water for ");
  Serial.print(PUMP_DURATION_MS / 1000);
  Serial.println(" seconds...");
  startPump();
  delay(PUMP_DURATION_MS);
  stopPump();

  // 6. Final pause
  delay(PAUSE_TIME_MS);

  Serial.println("=== Sequence Complete. Repeating in 5 seconds... ===\n");
  delay(5000); // Wait 5 seconds before repeating the entire sequence
}


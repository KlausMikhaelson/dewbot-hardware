#include <Arduino.h>
#include <Servo.h>
#include <WiFiNINA.h>
#include <ArduinoHttpClient.h>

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

const char* WIFI_SSID = "Klaus";
const char* WIFI_PASSWORD = "00000000";

// --- API Configuration ---
const char* API_SERVER = "ce885c85e1b4.ngrok-free.app";  // Domain only, no https://
const int API_PORT = 443;  // 443 for HTTPS, 80 for HTTP
const char* API_ENDPOINT = "/api/watered/";  // Will append plantId

// --- Camera Capture Configuration ---
const char* CAMERA_SERVER = "172.20.10.3";  // Camera server IP address
const int CAMERA_PORT = 80;  // HTTP port
const char* CAMERA_ENDPOINT = "/capture";  // Camera capture endpoint

// --- Mock Plant Data ---
// Demo plant ID and distance for testing
const char* MOCK_PLANT_ID = "cmik6abpg0007z3ztnaazil7p";
const float MOCK_PLANT_DISTANCE_CM = 120.0;  // Total distance: 100cm + 20cm = 120cm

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
 * Pivots the robot on the Left Wheel (at FULL speed).
 * Right Wheel moves forward, Left Wheel stops (STOP).
 */
void pivotLeft() {
  servoL.write(STOP);
  servoR.write(R_FULL_FORWARD); 
  Serial.println("ACTION: Pivoting Left (Right Wheel Active).");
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

/**
 * Sends POST request to camera server to capture an image.
 * @return true if request was successful, false otherwise
 */
bool captureImage() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("ERROR: WiFi not connected. Cannot capture image.");
    return false;
  }
  
  WiFiClient wifiClient;
  HttpClient client = HttpClient(wifiClient, CAMERA_SERVER, CAMERA_PORT);
  
  Serial.print("Capturing image: http://");
  Serial.print(CAMERA_SERVER);
  Serial.print(":");
  Serial.print(CAMERA_PORT);
  Serial.println(CAMERA_ENDPOINT);
  
  // Send POST request to capture endpoint
  // Empty body or minimal JSON if needed
  String contentType = "application/json";
  String postData = "{\"action\":\"capture\"}";
  
  client.post(CAMERA_ENDPOINT, contentType, postData);
  
  // Read the response
  int statusCode = client.responseStatusCode();
  String response = client.responseBody();
  
  Serial.print("Camera response status: ");
  Serial.println(statusCode);
  if (response.length() > 0) {
    Serial.print("Camera response: ");
    Serial.println(response);
  }
  
  client.stop();
  
  return (statusCode >= 200 && statusCode < 300);
}

/**
 * Connects to WiFi network (non-blocking, quick timeout).
 * @return true if connected successfully, false otherwise
 */
bool connectWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  
  int status = WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  const int MAX_ATTEMPTS = 5; // Only try for 5 seconds max - don't block robot
  
  while (status != WL_CONNECTED && attempts < MAX_ATTEMPTS) {
    delay(1000);
    status = WiFi.status();
    Serial.print(".");
    attempts++;
  }
  
  if (status == WL_CONNECTED) {
    Serial.println("\n✓ WiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    return true;
  } else {
    Serial.println("\n⚠ WiFi timeout - continuing without WiFi");
    return false;
  }
}

/**
 * Sends API request to notify that a plant has been watered.
 * Matches the API specification: POST /api/watered/:plantId
 * @param plantId The ID of the plant that was watered
 * @param moistureLevel Moisture level after watering (0-100), optional
 * @param temperature Temperature reading (°C), optional
 * @param humidity Humidity reading (%), optional
 * @return true if request was successful, false otherwise
 */
bool notifyPlantWatered(const char* plantId, int moistureLevel = 85, float temperature = -1, int humidity = -1) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("ERROR: WiFi not connected. Cannot send API request.");
    return false;
  }
  
  // Use SSL client for HTTPS (port 443)
  // Note: For ngrok or self-signed certificates, you may need to add certificate
  // Use Arduino IDE: Tools > WiFi101/WiFiNINA Firmware Updater to manage certificates
  WiFiSSLClient sslClient;
  
  // For ngrok, you might need to allow insecure connections temporarily
  // Uncomment the line below if you get SSL certificate errors:
  // sslClient.setInsecure(); // WARNING: Only for testing, not production!
  
  HttpClient client = HttpClient(sslClient, API_SERVER, API_PORT);
  
  // Build the endpoint URL with plantId (API spec: /api/watered/:plantId)
  String endpoint = String(API_ENDPOINT) + String(plantId);
  
  // Create JSON payload matching API specification
  String contentType = "application/json";
  String postData = "{";
  
  // moistureLevel is optional but recommended
  if (moistureLevel >= 0 && moistureLevel <= 100) {
    postData += "\"moistureLevel\":" + String(moistureLevel);
  }
  
  // Add optional sensor data
  if (temperature >= 0) {
    if (postData.length() > 1) postData += ",";
    postData += "\"temperature\":" + String(temperature, 1);
  }
  
  if (humidity >= 0 && humidity <= 100) {
    if (postData.length() > 1) postData += ",";
    postData += "\"humidity\":" + String(humidity);
  }
  
  // Add notes about the watering event
  if (postData.length() > 1) postData += ",";
  postData += "\"notes\":\"Robot automatic watering completed\"";
  
  postData += "}";
  
  Serial.println("\n--- Sending API Request ---");
  Serial.print("URL: https://");
  Serial.print(API_SERVER);
  Serial.print(":");
  Serial.print(API_PORT);
  Serial.println(endpoint);
  Serial.print("Payload: ");
  Serial.println(postData);
  
  // Send POST request
  client.post(endpoint, contentType, postData);
  
  // Read the response
  int statusCode = client.responseStatusCode();
  String response = client.responseBody();
  
  Serial.print("Status Code: ");
  Serial.println(statusCode);
  Serial.print("Response: ");
  Serial.println(response);
  
  client.stop();
  
  // Check for success (API returns 200 with success: true)
  if (statusCode == 200) {
    // Parse response to check for success field
    if (response.indexOf("\"success\":true") >= 0) {
      Serial.println("✓ API request successful!");
      return true;
    } else {
      Serial.println("✗ API returned 200 but success=false");
      return false;
    }
  } else if (statusCode == 404) {
    Serial.println("✗ Plant not found (404)");
    return false;
  } else if (statusCode == 400) {
    Serial.println("✗ Invalid request (400) - check moisture level range");
    return false;
  } else {
    Serial.print("✗ API request failed with status: ");
    Serial.println(statusCode);
    return false;
  }
}

void setup() {
  Serial.begin(9600);
  // Don't wait for serial - start immediately (non-blocking)
  delay(100); // Brief delay for serial to initialize
  
  Serial.println("\n=== Dewbot Hardware Control Started ===");
  Serial.println("Motors: L=Pin7, R=Pin8 | Pump: Fwd=Pin9, Bwd=Pin11");

  // 1. Attach Servos to Pins FIRST (most important)
  Serial.println("Initializing servos...");
  servoL.attach(PIN_L);
  servoR.attach(PIN_R);
  
  // 2. Initialize Motors to STOP
  stopMotors(); 
  Serial.println("✓ Servos attached and initialized to STOP.");
  delay(300);
  
  // 3. Initialize Water Pump Control Pins
  Serial.println("Initializing water pump...");
  pinMode(PUMP_FORWARDS_PIN, OUTPUT);
  pinMode(PUMP_BACKWARDS_PIN, OUTPUT);
  stopPump(); // Ensure pump is off initially
  Serial.println("✓ Water pump control initialized and stopped.");
  delay(300);
  
  // 4. Try to connect to WiFi (quick timeout, won't block robot)
  Serial.println("\n--- WiFi Setup (Quick attempt) ---");
  bool wifiConnected = connectWiFi();
  
  if (wifiConnected) {
    Serial.println("✓ WiFi ready for API requests.");
  } else {
    Serial.println("⚠ WiFi unavailable - robot will operate locally");
    Serial.println("  API requests will be skipped.");
  }
  
  Serial.println("\n=== Ready to Start Navigation Sequence ===");
  Serial.println("Starting in 2 seconds...\n");
  delay(2000); // Final pause before starting
}

void loop() {
  // --- Navigation and Water Pump Sequence ---
  
  Serial.println("\n=== Starting Navigation Sequence ===");
  Serial.println("Testing motor movement...");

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

  // 5. Pump water and capture image
  Serial.print("-> Step 5: Pumping water for ");
  Serial.print(PUMP_DURATION_MS / 1000);
  Serial.println(" seconds...");
  
  startPump();
  
  // Capture image while pumping (non-blocking, but happens during pump time)
  Serial.println("-> Triggering camera capture...");
  bool captureSuccess = captureImage();
  if (captureSuccess) {
    Serial.println("✓ Image captured successfully!");
  } else {
    Serial.println("✗ Image capture failed (check camera server/WiFi).");
  }
  
  // Pump water for the specified duration
  delay(PUMP_DURATION_MS);
  stopPump();
  
  // Send API notification after watering completes
  // Using mock sensor data - replace with actual sensor readings if available
  Serial.println("-> Sending API notification...");
  bool apiSuccess = notifyPlantWatered(
    MOCK_PLANT_ID,
    85,      // moistureLevel (0-100) - mock value, replace with sensor reading
    24.5,    // temperature (°C) - mock value, replace with sensor reading
    65       // humidity (%) - mock value, replace with sensor reading
  );
  
  if (apiSuccess) {
    Serial.println("✓ Watering event recorded successfully!");
  } else {
    Serial.println("✗ Failed to record watering event (check WiFi/API server).");
    Serial.println("  Continuing operation...");
  }

  // 6. Return to original position (Roomba-style)
  Serial.println("\n=== Returning to Starting Position ===");
  
  // Step 6a: Move backward 20cm (reverse of step 3)
  unsigned long returnBackwardTime1 = calculateTimeMs(SECOND_FORWARD_DISTANCE_CM, SPEED_BACKWARD_CM_S);
  moveBackward();
  Serial.print("-> Return Step 1: Driving Backward ");
  Serial.print(SECOND_FORWARD_DISTANCE_CM);
  Serial.print(" cm (estimated ");
  Serial.print(returnBackwardTime1 / 1000.0);
  Serial.println(" seconds).");
  delay(returnBackwardTime1);
  stopMotors();
  delay(PAUSE_TIME_MS);
  
  // Step 6b: Pivot Left 90 degrees (reverse of step 2)
  unsigned long returnPivotTime = calculatePivotTimeMs(PIVOT_ANGLE_DEG, SPEED_PIVOT_DEG_S);
  pivotLeft();
  Serial.print("-> Return Step 2: Pivoting Left ");
  Serial.print(PIVOT_ANGLE_DEG);
  Serial.print(" degrees (estimated ");
  Serial.print(returnPivotTime / 1000.0);
  Serial.println(" seconds).");
  delay(returnPivotTime);
  stopMotors();
  delay(PAUSE_TIME_MS);
  
  // Step 6c: Move backward 100cm (reverse of step 1)
  unsigned long returnBackwardTime2 = calculateTimeMs(FIRST_FORWARD_DISTANCE_CM, SPEED_BACKWARD_CM_S);
  moveBackward();
  Serial.print("-> Return Step 3: Driving Backward ");
  Serial.print(FIRST_FORWARD_DISTANCE_CM);
  Serial.print(" cm (estimated ");
  Serial.print(returnBackwardTime2 / 1000.0);
  Serial.println(" seconds).");
  delay(returnBackwardTime2);
  stopMotors();
  delay(PAUSE_TIME_MS);
  
  Serial.println("✓ Returned to starting position!");

  // 7. Final pause before next cycle
  Serial.println("\n=== Cycle Complete. Waiting 5 seconds before next cycle... ===\n");
  delay(5000); // Wait 5 seconds before repeating the entire sequence
}


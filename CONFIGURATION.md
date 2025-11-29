# Configuration Guide

## WiFi Setup

Update these constants in `src/main.cpp`:

```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
```

## API Server Configuration

Update these constants in `src/main.cpp`:

```cpp
const char* API_SERVER = "your-api-server.com";  // e.g., "192.168.1.100" or "api.example.com"
const int API_PORT = 80;  // Change to 443 for HTTPS
const char* API_ENDPOINT = "/watered/";  // Will append plantId
```

## Mock Plant Data

The demo uses these mock values (can be updated in `src/main.cpp`):

```cpp
const char* MOCK_PLANT_ID = "plant_001";
const float MOCK_PLANT_DISTANCE_CM = 120.0;  // Total distance: 100cm + 20cm
```

## API Request Format

When the pump starts, the robot sends a POST request to:
```
POST http://{API_SERVER}:{API_PORT}/watered/{plantId}
```

**Request Body (JSON):**
```json
{
  "plantId": "plant_001",
  "distance": 120.0,
  "pumpDuration": 3000,
  "timestamp": 12345678
}
```

## Expected API Response

The API endpoint should:
1. Accept POST requests at `/watered/{plantId}`
2. Parse the JSON payload
3. Save the watering event to the database
4. Return HTTP 200-299 status code for success

## Testing Without API Server

If you want to test without an API server, you can:
1. Use a local mock server (like `http-server` or `json-server`)
2. Or comment out the `notifyPlantWatered()` call temporarily


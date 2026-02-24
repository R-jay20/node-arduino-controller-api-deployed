#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h> // Install via Library Manager

// --- WiFi Configuration ---
const char* ssid = "YOUR_WIFI_SSID";         // Replace with your WiFi SSID
const char* password = "YOUR_WIFI_PASSWORD"; // Replace with your WiFi Password

// --- API Configuration ---
const char* apiBaseUrl = "http://192.168.1.100:3000"; // Replace with your Node.js API IP address and port
const char* apiKey = "your_super_secret_api_key_here"; // Must match the API_KEY in your .env file

// --- Relay Pin Definitions (Adjust for your board) ---
// Example for ESP32. For ESP8266, use D1, D2, etc., or GPIO numbers.
const int RELAY_PINS[] = {2, 4, 16, 17}; // GPIO pins for RELAY1, RELAY2, RELAY3, RELAY4
const int NUM_RELAYS = sizeof(RELAY_PINS) / sizeof(RELAY_PINS[0]);

// --- Relay State Management ---
struct Relay {
    int pin;
    int currentValue; // Value fetched from API (0, 1, or 2)
    bool isOn;        // Current physical state of the relay (true/false)
    unsigned long activationStartTime; // millis() when relay was turned ON
    unsigned long duration;            // How long it should stay ON (in ms)
    bool needsApiUpdate; // Flag to indicate if API needs to be called to set value back to 0
};

Relay relays[NUM_RELAYS];

// --- Timing Variables ---
unsigned long lastSensorFetchTime = 0;
const long sensorFetchInterval = 5000; // Fetch every 5 seconds

// --- Function Prototypes ---
void connectToWiFi();
void fetchSensorValues();
void handleRelays();
void updateRelayApi(int relayIndex);

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println("\nStarting Arduino IoT Client...");

    // Initialize relay structs and pins
    for (int i = 0; i < NUM_RELAYS; i++) {
        relays[i].pin = RELAY_PINS[i];
        relays[i].currentValue = 0;
        relays[i].isOn = false;
        relays[i].activationStartTime = 0;
        relays[i].duration = 0;
        relays[i].needsApiUpdate = false;

        pinMode(relays[i].pin, OUTPUT);
        digitalWrite(relays[i].pin, LOW); // Ensure relays are OFF initially
    }

    connectToWiFi();
}

void loop() {
    // Reconnect to WiFi if disconnected
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected. Reconnecting...");
        connectToWiFi();
        return; // Skip current loop iteration to allow reconnection
    }

    // Fetch sensor values periodically
    if (millis() - lastSensorFetchTime >= sensorFetchInterval) {
        fetchSensorValues();
        lastSensorFetchTime = millis();
    }

    // Handle each relay's state and timing
    handleRelays();
}

void connectToWiFi() {
    Serial.print("Connecting to WiFi: ");
    Serial.println(ssid);
    WiFi.begin(ssid, password);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) { // Try for 10 seconds
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi connected!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nFailed to connect to WiFi. Please check credentials and try again.");
        // In a real application, you might want to restart the ESP or enter a low-power mode.
    }
}

void fetchSensorValues() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Cannot fetch sensor values: WiFi not connected.");
        return;
    }

    HTTPClient http;
    String url = String(apiBaseUrl) + "/sensor-values";
    Serial.print("Fetching from: ");
    Serial.println(url);

    http.begin(url);
    http.addHeader("x-api-key", apiKey);

    int httpResponseCode = http.GET();

    if (httpResponseCode > 0) {
        Serial.printf("HTTP Response code: %d\n", httpResponseCode);
        String payload = http.getString();
        Serial.println("Payload: " + payload);

        // Parse JSON response
        StaticJsonDocument<200> doc; // Adjust size as needed
        DeserializationError error = deserializeJson(doc, payload);

        if (error) {
            Serial.print(F("deserializeJson() failed: "));
            Serial.println(error.f_str());
            return;
        }

        // Update local relay values based on API response
        for (int i = 0; i < NUM_RELAYS; i++) {
            String relayKey = "RELAY" + String(i + 1);
            int apiValue = doc[relayKey].as<int>();

            // Only update if the API value is different and the relay is not currently active
            // This prevents the API from overriding a relay that's in the middle of its ON cycle
            if (apiValue != relays[i].currentValue && !relays[i].isOn) {
                relays[i].currentValue = apiValue;
                Serial.printf("Relay %d target value updated to: %d\n", i + 1, relays[i].currentValue);
            }
        }
    } else {
        Serial.printf("Error fetching sensor values. HTTP Response code: %d\n", httpResponseCode);
    }
    http.end();
}

void handleRelays() {
    unsigned long currentTime = millis();

    for (int i = 0; i < NUM_RELAYS; i++) {
        // State 1: Relay needs to be turned ON
        if (!relays[i].isOn && (relays[i].currentValue == 1 || relays[i].currentValue == 2)) {
            digitalWrite(relays[i].pin, HIGH);
            relays[i].isOn = true;
            relays[i].activationStartTime = currentTime;
            relays[i].duration = (relays[i].currentValue == 1) ? 3000 : 10000; // 3s or 10s
            relays[i].needsApiUpdate = true; // Mark for API update after duration
            Serial.printf("Relay %d (Pin %d) turned ON for %lu ms.\n", i + 1, relays[i].pin, relays[i].duration);
        }
        // State 2: Relay is ON and waiting for duration to pass
        else if (relays[i].isOn && (currentTime - relays[i].activationStartTime >= relays[i].duration)) {
            digitalWrite(relays[i].pin, LOW);
            relays[i].isOn = false;
            Serial.printf("Relay %d (Pin %d) turned OFF after %lu ms.\n", i + 1, relays[i].pin, relays[i].duration);

            // Call API to set value back to 0 if it was activated by a 1 or 2
            if (relays[i].needsApiUpdate) {
                updateRelayApi(i);
                relays[i].currentValue = 0; // Optimistically update local state
                relays[i].needsApiUpdate = false;
            }
        }
        // State 3: Relay is OFF and its value is 0 (do nothing)
        // This is implicitly handled by the above conditions.
    }
}

void updateRelayApi(int relayIndex) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Cannot update relay API: WiFi not connected.");
        return;
    }

    HTTPClient http;
    String url = String(apiBaseUrl) + "/update-relay";
    Serial.print("Updating relay via API: ");
    Serial.println(url);

    http.begin(url);
    http.addHeader("x-api-key", apiKey);
    http.addHeader("Content-Type", "application/json");

    StaticJsonDocument<100> doc;
    doc["relayName"] = "RELAY" + String(relayIndex + 1);
    doc["value"] = 0;

    String requestBody;
    serializeJson(doc, requestBody);

    Serial.print("Request Body: ");
    Serial.println(requestBody);

    int httpResponseCode = http.POST(requestBody);

    if (httpResponseCode > 0) {
        Serial.printf("HTTP Response code for update: %d\n", httpResponseCode);
        String payload = http.getString();
        Serial.println("Update API Response: " + payload);
    } else {
        Serial.printf("Error updating relay via API. HTTP Response code: %d\n", httpResponseCode);
    }
    http.end();
}

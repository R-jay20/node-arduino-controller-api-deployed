// NodeMCU ESP8266 V3
// Sequential Relay Blink
// D5 → D6 → D7 → D8

const int relayPins[4] = {D5, D6, D7, D8};

// Set to true if your relay is ACTIVE LOW (most common)
const bool ACTIVE_LOW = true;

unsigned long previousMillis = 0;
const unsigned long interval = 1000; // 1 second

int currentRelay = 0;

void setup() {
  Serial.begin(115200);

  for (int i = 0; i < 4; i++) {
    pinMode(relayPins[i], OUTPUT);
    turnRelayOff(relayPins[i]);  // Start all OFF
  }

  Serial.println("Sequential relay blinking started...");
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    // Turn all relays OFF
    for (int i = 0; i < 4; i++) {
      turnRelayOff(relayPins[i]);
    }

    // Turn current relay ON
    turnRelayOn(relayPins[currentRelay]);

    Serial.print("Relay ");
    Serial.print(currentRelay + 1);
    Serial.println(" ON");

    // Move to next relay
    currentRelay++;
    if (currentRelay >= 4) {
      currentRelay = 0;
    }
  }
}

void turnRelayOn(int pin) {
  if (ACTIVE_LOW) {
    digitalWrite(pin, LOW);
  } else {
    digitalWrite(pin, HIGH);
  }
}

void turnRelayOff(int pin) {
  if (ACTIVE_LOW) {
    digitalWrite(pin, HIGH);
  } else {
    digitalWrite(pin, LOW);
  }
}
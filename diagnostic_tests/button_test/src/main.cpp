#include <Arduino.h>

struct Button {
  const char* name;
  const char* xiaoPin;
  uint8_t gpio;
  bool lastRaw;
  bool stable;
  uint32_t lastChangeMs;
  uint32_t pressedAtMs;
};

static constexpr uint32_t DEBOUNCE_MS = 25;
static constexpr uint32_t HEARTBEAT_MS = 5000;

static Button buttons[] = {
  {"Button 1", "D0", 1, HIGH, HIGH, 0, 0},
  {"Button 2", "D1", 2, HIGH, HIGH, 0, 0},
  {"Button 3", "D2", 3, HIGH, HIGH, 0, 0},
  {"Button 4", "D3", 4, HIGH, HIGH, 0, 0},
  {"Button 5", "D4", 5, HIGH, HIGH, 0, 0},
  {"Button 6", "D5", 6, HIGH, HIGH, 0, 0},
};

static constexpr size_t NUM_BUTTONS = sizeof(buttons) / sizeof(buttons[0]);
static uint32_t lastHeartbeatMs = 0;

static void printStates(const char* prefix) {
  Serial.print(prefix);
  for (size_t i = 0; i < NUM_BUTTONS; ++i) {
    int val = digitalRead(buttons[i].gpio);
    Serial.printf(" %s=%s", buttons[i].xiaoPin, val == LOW ? "LOW(pressed)" : "HIGH");
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  // Wait briefly for USB-CDC serial monitor to attach
  uint32_t start = millis();
  while (!Serial && (millis() - start) < 3000) {
    delay(10);
  }

  for (size_t i = 0; i < NUM_BUTTONS; ++i) {
    pinMode(buttons[i].gpio, INPUT_PULLUP);
  }
  delay(20);

  uint32_t now = millis();
  for (size_t i = 0; i < NUM_BUTTONS; ++i) {
    bool raw = digitalRead(buttons[i].gpio);
    buttons[i].lastRaw = raw;
    buttons[i].stable = raw;
    buttons[i].lastChangeMs = now;
    buttons[i].pressedAtMs = 0;
  }

  Serial.println();
  Serial.println("=== XIAO ESP32-S3 Plus 6-Button Test ===");
  Serial.println("Mode: INPUT_PULLUP (active LOW to GND)");
  for (size_t i = 0; i < NUM_BUTTONS; ++i) {
    Serial.printf("  %s -> %s (GPIO%u)\n", buttons[i].name, buttons[i].xiaoPin, buttons[i].gpio);
  }
  printStates("Initial states:");
  Serial.println("Press any button to log events...");
  lastHeartbeatMs = now;
}

void loop() {
  uint32_t now = millis();

  for (size_t i = 0; i < NUM_BUTTONS; ++i) {
    Button& b = buttons[i];
    bool raw = digitalRead(b.gpio);

    if (raw != b.lastRaw) {
      b.lastRaw = raw;
      b.lastChangeMs = now;
    }

    if ((now - b.lastChangeMs) >= DEBOUNCE_MS && raw != b.stable) {
      b.stable = raw;
      if (raw == LOW) {
        b.pressedAtMs = now;
        Serial.printf("[%lu ms] %s (%s / GPIO%u) PRESSED\n",
                      static_cast<unsigned long>(now), b.name, b.xiaoPin, b.gpio);
      } else {
        uint32_t heldMs = now - b.pressedAtMs;
        Serial.printf("[%lu ms] %s (%s / GPIO%u) RELEASED (held %lu ms)\n",
                      static_cast<unsigned long>(now), b.name, b.xiaoPin, b.gpio,
                      static_cast<unsigned long>(heldMs));
      }
    }
  }

  if ((now - lastHeartbeatMs) >= HEARTBEAT_MS) {
    lastHeartbeatMs = now;
    printStates("[heartbeat]");
  }

  delay(2);
}

#include <Arduino.h>
#include "S3XYButton.h"

// ESP32-C3 Super Mini pin definitions.
// BOOT button: GPIO9, pressed = LOW (strapping pin: holding it while
// powering up enters download mode; after boot it works as a normal button).
// Onboard blue LED: GPIO8, active LOW (LOW = on, HIGH = off).
#ifndef BUTTON_PIN
#define BUTTON_PIN 9
#endif
#ifndef LED_PIN
#define LED_PIN 8
#endif

static const uint32_t DEBOUNCE_MS = 30;
static const uint32_t LONG_PRESS_MS = 700;
static const uint32_t DOUBLE_CLICK_WINDOW_MS = 350;

static bool bleConnected = false;
static bool ledState = false;

static void ledWrite(bool on) {
  ledState = on;
  digitalWrite(LED_PIN, on ? LOW : HIGH);  // active LOW
}

static void blinkLed(uint8_t times, uint16_t onMs = 90, uint16_t offMs = 90) {
  for (uint8_t i = 0; i < times; i++) {
    ledWrite(true);
    delay(onMs);
    ledWrite(false);
    delay(offMs);
  }
  ledWrite(bleConnected);  // restore: solid on when connected, off otherwise
}

static void sendSingle() {
  if (!s3xy_ready()) {
    Serial.println("[button] single ignored: not connected/subscribed yet");
    blinkLed(3, 60, 60);
    return;
  }
  Serial.println("[button] single click");
  s3xy_send_single();
  blinkLed(1);
}

static void sendDouble() {
  if (!s3xy_ready()) {
    Serial.println("[button] double ignored: not connected/subscribed yet");
    blinkLed(3, 60, 60);
    return;
  }
  Serial.println("[button] double click");
  s3xy_send_double();
  blinkLed(2);
}

static void sendLong() {
  if (!s3xy_ready()) {
    Serial.println("[button] long ignored: not connected/subscribed yet");
    blinkLed(3, 60, 60);
    return;
  }
  Serial.println("[button] long press");
  s3xy_send_long();
  blinkLed(1, 300, 90);
}

static void onConnected() {
  bleConnected = true;
  Serial.println("[user] connected");
  ledWrite(true);
}

static void onDisconnected() {
  bleConnected = false;
  Serial.println("[user] disconnected");
  ledWrite(false);
}

// Button gesture state machine (single / double / long).
static bool lastRaw = HIGH;
static bool stableState = HIGH;
static uint32_t lastDebounceAt = 0;
static uint32_t pressStartedAt = 0;
static uint32_t releasedAt = 0;
static uint8_t clickCount = 0;
static bool longSent = false;
static bool waitingForSecondClick = false;

static void handleButton() {
  const uint32_t now = millis();
  const bool raw = digitalRead(BUTTON_PIN);

  if (raw != lastRaw) {
    lastRaw = raw;
    lastDebounceAt = now;
  }

  if ((now - lastDebounceAt >= DEBOUNCE_MS) && raw != stableState) {
    stableState = raw;
    if (stableState == LOW) {  // pressed
      pressStartedAt = now;
      longSent = false;
    } else {  // released
      const uint32_t duration = now - pressStartedAt;
      if (!longSent && duration < LONG_PRESS_MS) {
        clickCount++;
        releasedAt = now;
        waitingForSecondClick = true;
        if (clickCount >= 2) {
          clickCount = 0;
          waitingForSecondClick = false;
          sendDouble();
        }
      }
    }
  }

  if (stableState == LOW && !longSent && (now - pressStartedAt >= LONG_PRESS_MS)) {
    longSent = true;
    clickCount = 0;
    waitingForSecondClick = false;
    sendLong();
  }

  if (waitingForSecondClick && clickCount == 1 &&
      (now - releasedAt >= DOUBLE_CLICK_WINDOW_MS)) {
    clickCount = 0;
    waitingForSecondClick = false;
    sendSingle();
  }
}

static void handleSerial() {
  if (!Serial.available()) return;
  const char input = Serial.read();
  if (input == 'p') {
    sendSingle();
  } else if (input == 'd') {
    sendDouble();
  } else if (input == 'l') {
    sendLong();
  }
}

static void handleAdvertisingBlink() {
  static uint32_t lastToggleAt = 0;
  if (bleConnected) return;
  const uint32_t now = millis();
  if (now - lastToggleAt >= 500) {
    lastToggleAt = now;
    ledWrite(!ledState);
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  ledWrite(false);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  s3xy_on_connect(onConnected);
  s3xy_on_disconnect(onDisconnected);

  // Advertises as ENH_BTN and enters pairing mode on power-up.
  s3xy_begin("ENH_BTN");
  Serial.println("[user] ESP32-C3 Super Mini ready: BOOT(GPIO9) single/double/long, LED GPIO8");
}

void loop() {
  s3xy_loop();
  handleButton();
  handleSerial();
  handleAdvertisingBlink();
  delay(5);
}

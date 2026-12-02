#include <LiquidCrystal.h>

// LCD pins: RS=12, E=11, D4=6, D5=5, D6=4, D7=3
LiquidCrystal lcd(12, 11, 6, 5, 4, 3);

// ----- Pins -----
const uint8_t HALL_PIN       = 2;  // hall effect sensor
const uint8_t UNIT_BTN_PIN   = 8;  // toggle miles/km
const uint8_t RESET_BTN_PIN  = 9;  // reset odometer

// ----- Wheel data -----
const float WHEEL_CIRCUMFERENCE_M = 2.26f;  // meters

// ----- Hall ISR state -----
volatile unsigned long g_revCount = 0;          // total revolutions
volatile unsigned long g_lastPulseMicros = 0;   // time of last valid pulse
volatile unsigned long g_lastIntervalMicros = 0;// last interval between pulses

// Simple debounce for hall pulses (electrical chatter), in microseconds:
const unsigned long HALL_DEBOUNCE_US = 3000;    // 3 ms

// ----- Buttons (debounced edge detection) -----
bool unitBtnLastStable = HIGH;   //
bool resetBtnLastStable = HIGH;
unsigned long unitBtnLastChangeMs = 0;
unsigned long resetBtnLastChangeMs = 0;
const unsigned long BTN_DEBOUNCE_MS = 25;

// ----- Display/logic state -----
unsigned long lastDisplayMs = 0;
const unsigned long DISPLAY_PERIOD_MS = 250;

float totalDistance_m = 0.0f;
bool useMiles = false;
float speed_mps = 0.0f;

// Speed timeout: if no pulse for this long, force speed = 0
const unsigned long SPEED_TIMEOUT_MS = 1500;

// ---- Forward decl
void handleButtons(unsigned long nowMs);
void wheelISR();

void setup() {
  // Pins
  pinMode(HALL_PIN, INPUT_PULLUP);
  pinMode(UNIT_BTN_PIN, INPUT_PULLUP);
  pinMode(RESET_BTN_PIN, INPUT_PULLUP);

  // Interrupt: magnet makes sensor go HIGH, so trigger on RISING
  attachInterrupt(digitalPinToInterrupt(HALL_PIN), wheelISR, RISING);

  // LCD
  lcd.begin(16, 2);
  lcd.print("Bike Speedometer");
  delay(1200);
  lcd.clear();

  // debug
  Serial.begin(115200);
  Serial.println("Ready.");
}

void loop() {
  unsigned long nowMs = millis();
  unsigned long nowUs = micros();

  // ----- Copy volatile safely -----
  static unsigned long lastHandledCount = 0;
  unsigned long countSnapshot;
  unsigned long lastIntervalUsSnapshot;
  unsigned long lastPulseUsSnapshot;

  noInterrupts();
  countSnapshot = g_revCount;
  lastIntervalUsSnapshot = g_lastIntervalMicros;
  lastPulseUsSnapshot = g_lastPulseMicros;
  interrupts();

  // ----- Update distance from new revs since last loop -----
  if (countSnapshot > lastHandledCount) {
    unsigned long delta = countSnapshot - lastHandledCount;
    totalDistance_m += (float)delta * WHEEL_CIRCUMFERENCE_M;
    lastHandledCount = countSnapshot;
  }

  // ----- Compute speed from last interval; timeout to zero if stale -----
  if (lastIntervalUsSnapshot > 0 && (nowUs - lastPulseUsSnapshot) <= (SPEED_TIMEOUT_MS * 1000UL)) {
    // speed = distance / time = circumference / interval
    speed_mps = WHEEL_CIRCUMFERENCE_M / (lastIntervalUsSnapshot / 1e6f);
  } else {
    speed_mps = 0.0f;
  }

  // ----- Buttons (debounced edges) -----
  handleButtons(nowMs);

  // ----- Update LCD periodically -----
  if (nowMs - lastDisplayMs >= DISPLAY_PERIOD_MS) {
    lcd.clear();
    if (useMiles) {
      float mph = speed_mps * 2.237f;
      float mi  = totalDistance_m / 1609.34f;

      lcd.setCursor(0, 0);
      lcd.print("Speed:");
      lcd.print(mph, 1);
      lcd.print("mph");

      lcd.setCursor(0, 1);
      lcd.print("Dist:");
      lcd.print(mi, 2);
      lcd.print("mi");
    } else {
      float kmh = speed_mps * 3.6f;
      float km  = totalDistance_m / 1000.0f;

      lcd.setCursor(0, 0);
      lcd.print("Speed:");
      lcd.print(kmh, 1);
      lcd.print("km/h");

      lcd.setCursor(0, 1);
      lcd.print("Dist:");
      lcd.print(km, 2);
      lcd.print("km");
    }
    lastDisplayMs = nowMs;

    // // Debug
    // Serial.print("spd m/s: "); Serial.print(speed_mps);
    // Serial.print("  revs: ");  Serial.print(countSnapshot);
    // Serial.print("  dist m: "); Serial.println(totalDistance_m);
  }
}

// ----- Robust button handling -----
void handleButtons(unsigned long nowMs) {
  // Read raw
  int unitRaw  = digitalRead(UNIT_BTN_PIN);
  int resetRaw = digitalRead(RESET_BTN_PIN);

  // Debounce Unit button
  static int unitLastRaw = HIGH;
  if (unitRaw != unitLastRaw) {
    unitBtnLastChangeMs = nowMs;
    unitLastRaw = unitRaw;
  }
  // Set stable after debounce interval
  if ((nowMs - unitBtnLastChangeMs) >= BTN_DEBOUNCE_MS) {
    // Detect falling edge (HIGH -> LOW)
    if (unitBtnLastStable == HIGH && unitRaw == LOW) {
      useMiles = !useMiles;  // toggle units
    }
    unitBtnLastStable = unitRaw;
  }

  // Debounce Reset button
  static int resetLastRaw = HIGH;
  if (resetRaw != resetLastRaw) {
    resetBtnLastChangeMs = nowMs;
    resetLastRaw = resetRaw;
  }
  if ((nowMs - resetBtnLastChangeMs) >= BTN_DEBOUNCE_MS) {
    // Falling edge
    if (resetBtnLastStable == HIGH && resetRaw == LOW) {
      totalDistance_m = 0.0f;
      // Optional: also zero the revolution counter so debug matches
      noInterrupts();
      g_revCount = 0;
      interrupts();
    }
    resetBtnLastStable = resetRaw;
  }
}

// ----- Hall interrupt: capture intervals in micros with debounce -----
void wheelISR() {
  unsigned long nowUs = micros();
  unsigned long dt = nowUs - g_lastPulseMicros;

  if (dt > HALL_DEBOUNCE_US) {          // ignore chatter/double-triggers
    g_lastIntervalMicros = dt;
    g_lastPulseMicros = nowUs;
    g_revCount++;
  }
}

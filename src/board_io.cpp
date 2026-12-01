#include "board_io.h"
#include "pins.h"
#include <SPI.h>

// =====================================================================
// Settings (tune these on the bench)
// =====================================================================

// 24 V rail divider: R41 = 100k (top), R42 = 10k (bottom).
// If the printed rail voltage differs from a multimeter, adjust this ratio.
constexpr float RAIL_DIVIDER = (100.0f + 10.0f) / 10.0f;   // = 11.0

// Turn AMP_EN on once the rail has been above RAIL_ON_V for RAIL_ON_HOLD_MS.
// Turn it off as soon as the rail drops below RAIL_OFF_V.
// RELAY_EN is switched by the pedal (button J1), starts off, and is only allowed
// on while AMP_EN is on. If the rail drops, the relay turns off and stays off
// until the pedal turns it on again.
// The gap between the two thresholds stops the outputs chattering near the limit.
constexpr float    RAIL_ON_V       = 21.0f;
constexpr float    RAIL_OFF_V      = 19.0f;
constexpr uint32_t RAIL_ON_HOLD_MS = 200;


// Encoder: most detented encoders give 4 transitions per click.
// If one click moves the count by 2 or by 1/2, change this to 2 or 1.
constexpr int ENC_STEPS_PER_DETENT = 4;

// DAC SPI: 10 MHz, mode 0, MSB first (AD9102 interface, Milestone 4 section 4.2).
static const SPISettings DAC_SPI_SETTINGS(10000000, MSBFIRST, SPI_MODE0);

// =====================================================================
// Power: rail sensing and enables
// =====================================================================
enum class PowerState { OFF, WAIT_STABLE, ON };
static PowerState powerState = PowerState::OFF;
static uint32_t   stateSince = 0;
static float      railV = 0.0f;
static bool       railFilterPrimed = false;

static bool ampOn = false, relayOn = false;   // tracked here: output pins can't be read back reliably
static volatile bool relayToggleRequested = false;  // set from the BLE callback, handled in boardIoUpdate()

static void setAmp(bool on) {
  digitalWrite(PIN_AMP_EN, on ? HIGH : LOW);
  ampOn = on;
}

static void setRelay(bool on) {
  digitalWrite(PIN_RELAY_EN, on ? HIGH : LOW);
  relayOn = on;
}

static float readRailOnce() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_RAIL_SENSE);  // calibrated mV
  return (mv / 8.0f) / 1000.0f * RAIL_DIVIDER;
}

static void updatePower() {
  float v = readRailOnce();
  railV = railFilterPrimed ? railV + 0.3f * (v - railV) : v;  // light smoothing
  railFilterPrimed = true;

  uint32_t now = millis();

  // Any time the rail sags below the off threshold, shut down: relay first, then amp.
  if (railV < RAIL_OFF_V && powerState != PowerState::OFF) {
    setRelay(false);
    setAmp(false);
    powerState = PowerState::OFF;
    Serial.printf("[power] rail %.2f V below %.1f V -> AMP_EN and RELAY_EN off\n", railV, RAIL_OFF_V);
    return;
  }

  switch (powerState) {
    case PowerState::OFF:
      if (railV >= RAIL_ON_V) {
        powerState = PowerState::WAIT_STABLE;
        stateSince = now;
      }
      break;

    case PowerState::WAIT_STABLE:
      if (railV < RAIL_ON_V) {
        powerState = PowerState::OFF;                 // dipped, start over
      } else if (now - stateSince >= RAIL_ON_HOLD_MS) {
        setAmp(true);
        powerState = PowerState::ON;
        Serial.printf("[power] rail %.2f V -> AMP_EN on\n", railV);
      }
      break;

    case PowerState::ON:
      break;
  }
}

static void updateRelay() {
  if (!relayToggleRequested) return;
  relayToggleRequested = false;
  if (relayOn) {
    setRelay(false);
    Serial.println("[relay] off");
  } else if (ampOn) {
    setRelay(true);
    Serial.println("[relay] on");
  } else {
    Serial.printf("[relay] not turned on: rail %.2f V, AMP_EN is off\n", railV);
  }
}

void  relayToggle()   { relayToggleRequested = true; }
bool  relayIsOn()     { return relayOn; }
float railVolts()     { return railV; }
bool  powerEnabled()  { return powerState == PowerState::ON; }
bool  buckPowerGood() { return digitalRead(PIN_BUCK_PG) == HIGH; }

// =====================================================================
// Rotary encoder (interrupt-driven quadrature decoder)
// =====================================================================
static volatile int32_t encSteps = 0;   // raw transitions
static volatile uint8_t encPrev = 0;
static int32_t          encLastTaken = 0;

// Valid transitions give +1/-1; invalid ones (bounce, missed edge) give 0.
static const int8_t ENC_TABLE[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

static void IRAM_ATTR encoderIsr() {
  uint8_t ab = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  encSteps += ENC_TABLE[(encPrev << 2) | ab];
  encPrev = ab;
}

int32_t encoderPosition() {
  int32_t s = encSteps;   // 32-bit read is atomic on the ESP32-S3
  return s / ENC_STEPS_PER_DETENT;
}

int32_t encoderTakeDelta() {
  int32_t pos = encoderPosition();
  int32_t d = pos - encLastTaken;
  encLastTaken = pos;
  return d;
}

// =====================================================================
// DAC SPI
// =====================================================================
static SPIClass dacSpi(FSPI);

static uint16_t dacTransfer(uint16_t command, uint16_t data) {
  dacSpi.beginTransaction(DAC_SPI_SETTINGS);
  digitalWrite(PIN_DAC_CS, LOW);
  dacSpi.transfer16(command);
  uint16_t rx = dacSpi.transfer16(data);
  digitalWrite(PIN_DAC_CS, HIGH);
  dacSpi.endTransaction();
  return rx;
}

void dacWriteReg(uint16_t addr, uint16_t value) {
  dacTransfer(addr & 0x7FFF, value);
}

uint16_t dacReadReg(uint16_t addr) {
  return dacTransfer(0x8000 | (addr & 0x7FFF), 0x0000);
}

void dacReset() {
  digitalWrite(PIN_DAC_RESET, LOW);
  delayMicroseconds(10);
  digitalWrite(PIN_DAC_RESET, HIGH);
  delayMicroseconds(100);
}

void dacTrigger() {
  digitalWrite(PIN_DAC_TRIG, HIGH);
  delayMicroseconds(1);
  digitalWrite(PIN_DAC_TRIG, LOW);   // falling edge starts the pattern; held low while it runs
}

// =====================================================================
// Setup / update
// =====================================================================
void boardIoBegin() {
  // Enables: set the level before switching to output so they never glitch high at boot.
  digitalWrite(PIN_AMP_EN, LOW);
  digitalWrite(PIN_RELAY_EN, LOW);
  pinMode(PIN_AMP_EN, OUTPUT);
  pinMode(PIN_RELAY_EN, OUTPUT);

  pinMode(PIN_BUCK_PG, INPUT);      // power-good is usually open-drain with an external pull-up
  pinMode(PIN_RAIL_SENSE, INPUT);   // analog input (default attenuation reads up to ~3.1 V)

  // Encoder: internal pull-ups, interrupts on both edges of both channels.
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  encPrev = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encoderIsr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), encoderIsr, CHANGE);

  // DAC control lines idle: CS high (deselected), reset released, trigger high.
  digitalWrite(PIN_DAC_CS, HIGH);
  digitalWrite(PIN_DAC_RESET, HIGH);
  digitalWrite(PIN_DAC_TRIG, HIGH);
  pinMode(PIN_DAC_CS, OUTPUT);
  pinMode(PIN_DAC_RESET, OUTPUT);
  pinMode(PIN_DAC_TRIG, OUTPUT);
  dacSpi.begin(PIN_DAC_SCLK, PIN_DAC_SDO, PIN_DAC_SDIO, -1);  // CS driven by hand above

  Serial.println("[io] pins configured");
}

void boardIoUpdate() {
  updatePower();
  updateRelay();

  // Print encoder movement (reads the position only, so encoderTakeDelta() is left for real use).
  static int32_t lastPos = 0;
  int32_t pos = encoderPosition();
  if (pos != lastPos) {
    Serial.printf("[enc] position %ld\n", (long)pos);
    lastPos = pos;
  }

  // Status line once a second for bench testing.
  static uint32_t lastPrint = 0;
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();
    Serial.printf("[status] rail %.2f V | AMP_EN %d | RELAY_EN %d | BUCK_PG %d\n",
                  railV, ampOn, relayOn, buckPowerGood());
  }
}

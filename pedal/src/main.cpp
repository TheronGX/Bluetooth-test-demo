// Foot pedal: Seeed Studio XIAO ESP32S3 (102010634) as a BLE client.
// Each press of the footswitch toggles the mode and writes '0' or '1' to the
// main ESP32-S3-DevKitC-1 (BLE server, see ../src/main.cpp).
// Each press of button J2 toggles the green LED on the main board and writes
// 'G' (on) or 'g' (off).
//
// Wiring: footswitch between D1 (GPIO2) and GND; button J2 between D2 (GPIO3)
// and GND. The internal pull-ups are used, so no external resistors are needed.
// Onboard LED (GPIO21, active low): blinking = searching, solid = connected.

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEClient.h>
#include <BLEScan.h>

// Must match the receiver (src/main.cpp)
static BLEUUID SERVICE_UUID("4fafc201-1fb5-459e-8fcc-c5c9c331914b");
static BLEUUID CHARACTERISTIC_UUID("beb5483e-36e1-4688-b7f5-ea07361b26a8");

constexpr int PIN_SWITCH = D1;        // footswitch to GND
constexpr int PIN_J2 = D3;            // button J2 to GND (change if J2 is wired elsewhere)
constexpr int PIN_LED = LED_BUILTIN;  // GPIO21, active low
constexpr uint32_t DEBOUNCE_MS = 30;
constexpr uint32_t SCAN_SECONDS = 3;

static BLEAdvertisedDevice *target = nullptr;  // receiver found by the scan
static BLEClient *client = nullptr;
static BLERemoteCharacteristic *modeChar = nullptr;
static volatile bool connected = false;
static bool needSync = false;  // send the current mode right after (re)connecting

static uint8_t mode = 0;       // 0 = channel A (triangle), 1 = channel B (modified)
static uint8_t green = 0;      // 0 = green LED off, 1 = green LED on (button J2)

// ---------- BLE callbacks ----------
class ScanCallbacks : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice dev) override {
    if (dev.haveServiceUUID() && dev.isAdvertisingService(SERVICE_UUID)) {
      Serial.printf("Found receiver at %s\n", dev.getAddress().toString().c_str());
      BLEDevice::getScan()->stop();
      delete target;
      target = new BLEAdvertisedDevice(dev);
    }
  }
};

class ClientCallbacks : public BLEClientCallbacks {
  void onConnect(BLEClient *) override {}
  void onDisconnect(BLEClient *) override {
    connected = false;
    modeChar = nullptr;
    Serial.println("Disconnected from receiver");
  }
};

// ---------- Helpers ----------
static bool connectToReceiver() {
  if (!client) {
    client = BLEDevice::createClient();
    client->setClientCallbacks(new ClientCallbacks());
  }
  Serial.println("Connecting...");
  if (!client->connect(target)) {
    Serial.println("Connect failed");
    return false;
  }
  BLERemoteService *svc = client->getService(SERVICE_UUID);
  if (!svc) {
    Serial.println("Mode service not found on receiver");
    client->disconnect();
    return false;
  }
  modeChar = svc->getCharacteristic(CHARACTERISTIC_UUID);
  if (!modeChar || !modeChar->canWrite()) {
    Serial.println("Mode characteristic missing or not writable");
    client->disconnect();
    return false;
  }
  connected = true;
  needSync = true;
  Serial.println("Connected to receiver");
  return true;
}

static void sendMode() {
  if (!connected || !modeChar) return;
  uint8_t c = mode ? '1' : '0';
  modeChar->writeValue(&c, 1, true);  // write with response so delivery is confirmed
  Serial.printf("Sent mode %c\n", c);
}

static void sendGreen() {
  if (!connected || !modeChar) return;
  uint8_t c = green ? 'G' : 'g';
  modeChar->writeValue(&c, 1, true);
  Serial.printf("Sent green %c\n", c);
}

// Debounced push button wired to GND (internal pull-up).
struct Button {
  int pin;
  int stable = HIGH, last = HIGH;
  uint32_t changedAt = 0;
  explicit Button(int p) : pin(p) {}

  // Returns true once per press (falling edge after the input has been stable).
  bool pressed() {
    int now = digitalRead(pin);
    if (now != last) {
      last = now;
      changedAt = millis();
    }
    if (millis() - changedAt >= DEBOUNCE_MS && now != stable) {
      stable = now;
      return stable == LOW;
    }
    return false;
  }
};

static Button pedal(PIN_SWITCH);
static Button buttonJ2(PIN_J2);

static void updateLed() {
  bool on = connected || ((millis() / 250) % 2);  // solid when connected, blink otherwise
  digitalWrite(PIN_LED, on ? LOW : HIGH);         // active low
}

// ---------- Arduino ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_SWITCH, INPUT_PULLUP);
  pinMode(PIN_J2, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);

  BLEDevice::init("FootPedal");
  BLEScan *scan = BLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(new ScanCallbacks());
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);
  Serial.println("Foot pedal ready, searching for receiver...");
}

void loop() {
  // Pedal press: toggle mode. If not connected, the new mode is sent on reconnect.
  if (pedal.pressed()) {
    mode ^= 1;
    Serial.printf("Pedal pressed -> mode %u\n", mode);
    sendMode();
  }

  // Button J2: toggle the green LED on the main board. Also re-sent on reconnect.
  if (buttonJ2.pressed()) {
    green ^= 1;
    Serial.printf("J2 pressed -> green %u\n", green);
    sendGreen();
  }

  if (!connected) {
    if (target) {
      if (!connectToReceiver()) {
        delete target;  // rescan next time
        target = nullptr;
      }
    } else {
      BLEDevice::getScan()->start(SCAN_SECONDS, false);  // blocks up to SCAN_SECONDS
      BLEDevice::getScan()->clearResults();
    }
  } else if (needSync) {
    needSync = false;
    sendMode();   // keep the receiver in step after a reconnect or receiver reset
    sendGreen();
  }

  updateLed();
  delay(5);
}

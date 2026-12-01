// Foot pedal: Seeed Studio XIAO ESP32S3 (102010634) as a BLE client.
// Two buttons send commands to the main ESP32-S3-DevKitC-1 (BLE server, see
// ../src/main.cpp). The main board keeps the state; the pedal only says "toggle".
//   Footswitch -> 'C' : toggle the RGB LED between green and blue (starts green)
//   Button J1  -> 'R' : toggle the relay on/off (starts off)
// Presses made while not connected are ignored (the LED blinks while searching).
//
// Wiring: footswitch between D1 (GPIO2) and GND; button J1 between D3 (GPIO4)
// and GND. The internal pull-ups are used, so no external resistors are needed.
// Onboard LED (GPIO21, active low): blinking = searching, solid = connected.

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEClient.h>
#include <BLEScan.h>

// Must match the receiver (src/main.cpp)
static BLEUUID SERVICE_UUID("4fafc201-1fb5-459e-8fcc-c5c9c331914b");
static BLEUUID CHARACTERISTIC_UUID("beb5483e-36e1-4688-b7f5-ea07361b26a8");

constexpr int PIN_SWITCH = D1;        // footswitch to GND -> toggle LED color
constexpr int PIN_J1 = D3;            // button J1 to GND  -> toggle relay
constexpr int PIN_LED = LED_BUILTIN;  // GPIO21, active low
constexpr uint32_t DEBOUNCE_MS = 30;
constexpr uint32_t SCAN_SECONDS = 3;

static BLEAdvertisedDevice *target = nullptr;  // receiver found by the scan
static BLEClient *client = nullptr;
static BLERemoteCharacteristic *modeChar = nullptr;
static volatile bool connected = false;

constexpr uint8_t CMD_TOGGLE_COLOR = 'C';
constexpr uint8_t CMD_TOGGLE_RELAY = 'R';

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
  Serial.println("Connected to receiver");
  return true;
}

static void sendCommand(uint8_t cmd, const char *who) {
  if (!connected || !modeChar) {
    Serial.printf("%s pressed -> not connected, ignored\n", who);
    return;
  }
  modeChar->writeValue(&cmd, 1, true);  // write with response so delivery is confirmed
  Serial.printf("%s pressed -> sent %c\n", who, cmd);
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
static Button buttonJ1(PIN_J1);

static void updateLed() {
  bool on = connected || ((millis() / 250) % 2);  // solid when connected, blink otherwise
  digitalWrite(PIN_LED, on ? LOW : HIGH);         // active low
}

// ---------- Arduino ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_SWITCH, INPUT_PULLUP);
  pinMode(PIN_J1, INPUT_PULLUP);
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
  if (pedal.pressed()) sendCommand(CMD_TOGGLE_COLOR, "Footswitch");
  if (buttonJ1.pressed()) sendCommand(CMD_TOGGLE_RELAY, "J1");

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
  }

  updateLed();
  delay(5);
}

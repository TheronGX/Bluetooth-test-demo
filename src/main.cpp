#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

// Onboard WS2812 RGB LED pin on ESP32-S3-DevKitC-1
constexpr gpio_num_t LED_RGB = GPIO_NUM_38;

#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

// Commands written to the characteristic:
//   '1' / '0' : mode on / off (footswitch)  -> blue on the RGB LED
//   'G' / 'g' : green LED on / off (button J2 on the pedal)
// Both can be on at once; the RGB LED then shows both colors mixed.
static bool modeOn = false;
static bool greenOn = false;

static void updateLed() {
    uint8_t g = greenOn ? 150 : (modeOn ? 6 : 0);
    uint8_t b = modeOn ? 150 : 0;
    neopixelWrite(LED_RGB, 0, g, b);
}

// Restart advertising after a disconnect so the pedal (or laptop) can reconnect
// without resetting this board.
class ServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer *pServer) override {
        Serial.println("BLE client connected");
    }
    void onDisconnect(BLEServer *pServer) override {
        Serial.println("BLE client disconnected, advertising again");
        BLEDevice::startAdvertising();
    }
};

class LEDCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) override {
        String value = pCharacteristic->getValue().c_str();
        if (value.length() == 0) return;
        switch (value[0]) {
            case '1': modeOn = true;   Serial.println("BLE Command Received: mode ON");   break;
            case '0': modeOn = false;  Serial.println("BLE Command Received: mode OFF");  break;
            case 'G': greenOn = true;  Serial.println("BLE Command Received: green ON");  break;
            case 'g': greenOn = false; Serial.println("BLE Command Received: green OFF"); break;
            default:
                Serial.printf("BLE Command Received: unknown '%c'\n", value[0]);
                return;
        }
        updateLed();
    }
};

void setup() {
  Serial.begin(115200);
  
  // Clear RGB LED state on boot
  updateLed();

  // Initialize BLE
  BLEDevice::init("ESP32_S3_LED_Control");
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Create Write Characteristic
  BLECharacteristic *pCharacteristic = pService->createCharacteristic(
                                          CHARACTERISTIC_UUID,
                                          BLECharacteristic::PROPERTY_WRITE
                                        );

  pCharacteristic->setCallbacks(new LEDCallbacks());
  pService->start();

  // Start Advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->start();

  Serial.println("BLE Ready on ESP32-S3. Waiting for commands...");
}

void loop() {
  delay(1000);
}


/* LED Blink Test Code
void setup() {
  Serial.begin(115200);
  delay(2000); // Allow time for Serial to initialize
  Serial.println("ESP32-S3 BLE Test Demo");
  Serial.println("[TEST] LED Blink");
}

void loop() {
  neopixelWrite(LED_RGB, 255, 0, 0); // Red
  Serial.println("LED ON (Red)");
  delay(1000);
  neopixelWrite(LED_RGB, 0, 255, 0); // Green
  Serial.println("LED ON (Green)");
  delay(1000);
}
  */
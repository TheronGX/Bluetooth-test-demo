#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include "pins.h"
#include "board_io.h"

// Onboard WS2812 RGB LED pin on ESP32-S3-DevKitC-1
constexpr uint8_t LED_RGB = PIN_LED_RGB;

#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

// Commands written to the characteristic (one byte), sent by the pedal:
//   'C' : toggle the RGB LED between green and blue (footswitch). Starts green.
//   'R' : toggle the relay on/off (button J1). Starts off. See board_io.cpp.
enum Color : uint8_t { COLOR_GREEN = 'G', COLOR_BLUE = 'B' };
static Color color = COLOR_GREEN;

static void updateLed() {
    if (color == COLOR_GREEN) neopixelWrite(LED_RGB, 0, 150, 0);
    else                neopixelWrite(LED_RGB, 0, 6, 150);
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
            case 'C':
                color = (color == COLOR_GREEN) ? COLOR_BLUE : COLOR_GREEN;
                Serial.printf("BLE Command Received: color -> %s\n", color == COLOR_GREEN ? "green" : "blue");
                break;
            case 'R':
                Serial.println("BLE Command Received: relay toggle");
                relayToggle();
                return;
            default:
                Serial.printf("BLE Command Received: unknown '%c'\n", value[0]);
                return;
        }
        updateLed();
    }
};

void setup() {
  Serial.begin(115200);

  // I/O first so AMP_EN / RELAY_EN are driven low as early as possible
  boardIoBegin();

  // Start green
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
  boardIoUpdate();   // rail sensing, AMP_EN / RELAY_EN, encoder
  delay(10);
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
# Bluetooth-test-demo

BLE link between the foot pedal and the main board.

| Folder | Board | Role |
|---|---|---|
| `src/` (repo root project) | ESP32-S3-DevKitC-1-N8R8 | BLE server "ESP32_S3_LED_Control". Writing `'1'`/`'0'` to the characteristic sets the mode (currently shown on the RGB LED). |
| `pedal/` (separate PlatformIO project) | Seeed Studio XIAO ESP32S3 (102010634) | BLE client. Each footswitch press toggles the mode and sends it. |
| `ble_controller.py` | Laptop | Test client: type `1`/`0` to send modes without the pedal. |

## Pedal wiring
- Footswitch between **D1** and **GND** (internal pull-up, no resistor needed).
- Onboard LED blinks while searching, stays on when connected.

## Building
- Main board: open the repo root in PlatformIO and upload.
- Pedal: open the `pedal/` folder in PlatformIO and upload.

Only one BLE client can be connected to the main board at a time, so close `ble_controller.py` before testing the pedal.

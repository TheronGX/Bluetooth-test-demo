# Bluetooth-test-demo

BLE link between the foot pedal and the main board.

| Folder | Board | Role |
|---|---|---|
| `src/` (repo root project) | ESP32-S3-DevKitC-1-N8R8 | BLE server "ESP32_S3_LED_Control". Writing `'1'`/`'0'` to the characteristic sets the mode (currently shown on the RGB LED). |
| `pedal/` (separate PlatformIO project) | Seeed Studio XIAO ESP32S3 (102010634) | BLE client. Each footswitch press toggles the mode and sends it; each press of button J2 toggles the main board's green LED. |
| `ble_controller.py` | Laptop | Test client: type `1`/`0` to send modes without the pedal. |

## Pedal wiring
- Footswitch between **D1** and **GND** (internal pull-up, no resistor needed).
- Button **J2** between **D2** and **GND** (internal pull-up). Change `PIN_J2` in `pedal/src/main.cpp` if J2 is wired to a different pin.

## Commands (one byte written to the characteristic)
| Byte | Meaning |
|---|---|
| `1` / `0` | Mode on / off (footswitch) – blue on the RGB LED |
| `G` / `g` | Green LED on / off (button J2) |
- Onboard LED blinks while searching, stays on when connected.

## Building
- Main board: open the repo root in PlatformIO and upload.
- Pedal: open the `pedal/` folder in PlatformIO and upload.

Only one BLE client can be connected to the main board at a time, so close `ble_controller.py` before testing the pedal.

# Bluetooth-test-demo

BLE link between the foot pedal and the main board.

| Folder | Board | Role |
|---|---|---|
| `src/` (repo root project) | ESP32-S3-DevKitC-1-N8R8 | BLE server "ESP32_S3_LED_Control". Writing `'G'`/`'B'` to the characteristic sets the RGB LED to green/blue. Starts green. |
| `pedal/` (separate PlatformIO project) | Seeed Studio XIAO ESP32S3 (102010634) | BLE client. Button J1 selects green, the footswitch selects blue. Pressing the button for the color already showing does nothing. |
| `ble_controller.py` | Laptop | Test client: type `G`/`B` to send colors without the pedal. |

## Pedal wiring
- Footswitch between **D1** and **GND** (internal pull-up, no resistor needed).
- Button **J1** between **D3** and **GND** (internal pull-up).

## Commands (one byte written to the characteristic)
| Byte | Meaning |
|---|---|
| `G` | Green (button J1) – startup color |
| `B` | Blue (footswitch) |
- Onboard LED blinks while searching, stays on when connected.

## Building
- Main board: open the repo root in PlatformIO and upload.
- Pedal: open the `pedal/` folder in PlatformIO and upload.

Only one BLE client can be connected to the main board at a time, so close `ble_controller.py` before testing the pedal.

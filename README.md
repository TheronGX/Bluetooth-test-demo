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

## Main board pins
Defined in `src/pins.h`, I/O code in `src/board_io.cpp`.

| Signal | GPIO | Notes |
|---|---|---|
| Rail sense | 1 | 24 V through 100k/10k divider (~2.18 V at 24 V) |
| AMP_EN | 4 | LM5105 enable. On after rail ≥ 21 V for 200 ms; off below 19 V |
| BUCK_PG | 5 | Buck power-good input (read only) |
| ENC_A / ENC_B | 6 / 7 | Rotary encoder, internal pull-ups, interrupt decoding |
| DAC_CS | 10 | SPI chip select, active low |
| SDIO | 11 | SPI MOSI |
| SCLK | 12 | SPI clock, 10 MHz mode 0 |
| SDO | 13 | SPI MISO |
| DAC_Reset | 14 | Active low |
| DAC_Trig | 15 | Falling edge starts pattern |
| RELAY_EN | 16 | On 250 ms after AMP_EN; off first |

## Building
- Main board: open the repo root in PlatformIO and upload.
- Pedal: open the `pedal/` folder in PlatformIO and upload.

Only one BLE client can be connected to the main board at a time, so close `ble_controller.py` before testing the pedal.

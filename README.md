# Bluetooth-test-demo

BLE link between the foot pedal and the main board.

| Folder | Board | Role |
|---|---|---|
| `src/` (repo root project) | ESP32-S3-DevKitC-1-N8R8 | BLE server "ESP32_S3_LED_Control". Receives one-byte commands from the pedal (see below). |
| `pedal/` (separate PlatformIO project) | Seeed Studio XIAO ESP32S3 (102010634) | BLE client. The footswitch toggles the LED color, button J1 toggles the relay. |
| `ble_controller.py` | Laptop | Test client: type `C`/`R` to send commands without the pedal. |

## Pedal wiring
- Footswitch between **D1** and **GND** (internal pull-up, no resistor needed).
- Button **J1** between **D3** and **GND** (internal pull-up).

## Commands (one byte written to the characteristic)
| Byte | Meaning |
|---|---|
| `C` | Toggle RGB LED green/blue (footswitch). Starts green |
| `R` | Toggle relay (button J1). Starts off; only turns on while the 24 V rail is good |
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
| RELAY_EN | 16 | Toggled by pedal button J1. Starts off; forced off if the rail drops |

## Building
- Main board: open the repo root in PlatformIO and upload.
- Pedal: open the `pedal/` folder in PlatformIO and upload.

Only one BLE client can be connected to the main board at a time, so close `ble_controller.py` before testing the pedal.

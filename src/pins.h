// Main board pin map: ESP32-S3-DevKitC-1-N8R8 (MCU1 on the schematic).
// Keep this file in step with the schematic.
#pragma once
#include <Arduino.h>

// ---------- Power sensing and enables ----------
// GPIO1 reads the 24 V rail through R41 (100k) / R42 (10k), filtered by C64 (0.1 uF).
// ADC voltage = Vrail * 10k / (100k + 10k), so 24 V -> about 2.18 V.
constexpr int PIN_RAIL_SENSE = 1;    // GPIO1, ADC1_CH0 (ADC1 works alongside Bluetooth)
constexpr int PIN_AMP_EN     = 4;    // GPIO4  -> LM5105 enable, active high
constexpr int PIN_BUCK_PG    = 5;    // GPIO5  <- buck converter power-good
constexpr int PIN_RELAY_EN   = 16;   // GPIO16 -> relay enable, active high

// ---------- Rotary encoder ----------
constexpr int PIN_ENC_A = 6;         // GPIO6, channel A
constexpr int PIN_ENC_B = 7;         // GPIO7, channel B

// ---------- DAC (AD9102) SPI ----------
// GPIO10-13 are the ESP32-S3's native FSPI pins, so the SPI peripheral uses them directly.
constexpr int PIN_DAC_CS    = 10;    // GPIO10, chip select, active low
constexpr int PIN_DAC_SDIO  = 11;    // GPIO11, MOSI (ESP32 -> DAC)
constexpr int PIN_DAC_SCLK  = 12;    // GPIO12, SPI clock
constexpr int PIN_DAC_SDO   = 13;    // GPIO13, MISO (DAC -> ESP32, register readback)
constexpr int PIN_DAC_RESET = 14;    // GPIO14, reset, active low
constexpr int PIN_DAC_TRIG  = 15;    // GPIO15, trigger, falling edge starts the pattern

// ---------- Onboard ----------
constexpr int PIN_LED_RGB = 38;      // WS2812 RGB LED on the DevKitC-1

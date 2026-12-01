// Main board I/O: 24 V rail sensing, AMP_EN / RELAY_EN, rotary encoder, DAC SPI.
#pragma once
#include <Arduino.h>

// ---------- Setup and update ----------
void boardIoBegin();    // call once at the start of setup()
void boardIoUpdate();   // call often from loop() (every ~10 ms)

// ---------- Power ----------
float railVolts();      // last filtered 24 V rail reading, in volts
bool  powerEnabled();   // true when AMP_EN is on (rail is good)

// ---------- Relay ----------
void  relayToggle();    // safe to call from the BLE callback; applied in boardIoUpdate()
bool  relayIsOn();      // starts off; only turns on while AMP_EN is on
bool  buckPowerGood();  // state of BUCK_PG

// ---------- Rotary encoder ----------
int32_t encoderPosition();          // counts since boot (one count per detent)
int32_t encoderTakeDelta();         // counts since the last call; use for volume etc.

// ---------- DAC SPI ----------
// One AD9102 register access: 16-bit command word (bit 15 = 1 read, 0 write;
// bits 14-0 = address), then one 16-bit data word, inside one CS-low transaction.
void     dacWriteReg(uint16_t addr, uint16_t value);
uint16_t dacReadReg(uint16_t addr);
void     dacReset();        // pulse DAC_Reset low
void     dacTrigger();      // falling edge on DAC_Trig starts the pattern

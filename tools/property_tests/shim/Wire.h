// Fake I2C bus for the laptop tests (the real servo code only needs it to compile).
#pragma once
#include <cstdint>
struct TwoWire {
  void begin(int, int) {}
  void setClock(uint32_t) {}
  void beginTransmission(uint8_t) {}
  uint8_t endTransmission() { return 4; }   // "nothing there"
};
extern TwoWire Wire;

// A fake PCA9685 servo-driver chip for the laptop tests.
// It does nothing except WRITE DOWN everything the robot's real servo code tells the chip,
// with the (virtual) time of each call. The tests then check that list.
#pragma once
#include <cstdint>
#include <vector>

extern unsigned long simNowMs;

// kind 0 = setPWM(channel, on, off)   (a pulse; on == off == 0 means "output OFF")
// kind 1 = wakeup()    kind 2 = sleep()
// kind 3 = a direct setServoAngle() call by a move (a = the angle the move asked for)
struct PwmEvent { unsigned long t; int kind; int ch; int a; int b; };
extern std::vector<PwmEvent> pwmLog;

class Adafruit_PWMServoDriver {
 public:
  Adafruit_PWMServoDriver(uint8_t = 0x40) {}
  void begin() {}
  void setOscillatorFrequency(uint32_t) {}
  void setPWMFreq(float) {}
  void setPWM(uint8_t channel, uint16_t on, uint16_t off) { pwmLog.push_back({simNowMs, 0, channel, on, off}); }
  void wakeup() { pwmLog.push_back({simNowMs, 1, -1, 0, 0}); }
  void sleep() { pwmLog.push_back({simNowMs, 2, -1, 0, 0}); }
};

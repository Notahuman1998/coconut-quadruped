#ifndef SESAME_SERVO_CONTROLLER_H
#define SESAME_SERVO_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

#ifdef USE_PCA9685
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// ======================================================================
// --- PCA9685 16-CHANNEL I2C SERVO CONTROLLER (Channels 0 - 7) ---
// ======================================================================
// Channel Mapping on PCA9685 Board:
//   CH 0 -> R1 (Front-Right Hip)   | CH 4 -> R4 (Rear-Right Foot)
//   CH 1 -> R2 (Rear-Right Hip)    | CH 5 -> R3 (Front-Right Foot)
//   CH 2 -> L1 (Front-Left Hip)    | CH 6 -> L3 (Front-Left Foot)
//   CH 3 -> L2 (Rear-Left Hip)     | CH 7 -> L4 (Rear-Left Foot)
Adafruit_PWMServoDriver pca9685 = Adafruit_PWMServoDriver(PCA9685_I2C_ADDR);

inline void initServos() {
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000); // Standard 100kHz I2C clock for reliable PCA9685 + OLED sharing

  // Quick I2C scan to verify PCA9685 (0x40) and OLED (0x3C) wiring on boot
  Serial.printf("[I2C] Scanning bus on SDA=GPIO%d, SCL=GPIO%d...\n", I2C_SDA, I2C_SCL);
  uint8_t foundCount = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  -> Found I2C device at 0x%02X %s\n", addr,
                    (addr == 0x40) ? "(PCA9685 Servo Driver)" :
                    (addr == 0x3C) ? "(SSD1306 OLED Display)" :
                    (addr == 0x68 || addr == 0x69) ? "(MPU6050 6-Axis IMU)" : "");
      foundCount++;
    }
  }
  if (foundCount == 0) {
    Serial.printf("  ⚠️ [WARNING] No I2C devices found! Check SDA(D4/GPIO%d), SCL(D5/GPIO%d), VCC(3.3V), and GND.\n", I2C_SDA, I2C_SCL);
  }

  pca9685.begin();
  pca9685.setOscillatorFrequency(PCA9685_OSC_FREQ);
  pca9685.setPWMFreq(SERVO_PWM_FREQ_HZ);
  delay(10);
  Serial.println("[Servo] PCA9685 16-Channel I2C Driver initialized at 0x40 (50Hz, Phase-Staggered 580-2320us)");
}

// Phase-Staggered PCA9685 PWM writer (eliminates 8-servo simultaneous Ground Bounce resets!):
// Standard writeMicroseconds() turns ON all 8 servos at tick 0 of every 20ms frame, creating a huge
// simultaneous current & GND spike. By offsetting each channel's ON tick by (channel * 450) ticks
// (~2.2ms apart), only ONE servo pulse turns on at a time across the 20ms cycle!
inline void writePhaseStaggeredUs(uint8_t channel, uint16_t pulseUs) {
  uint16_t pulseTicks = (uint16_t)(((uint32_t)pulseUs * 4096UL) / 20000UL);
  uint16_t onTick     = (uint16_t)((channel * 450U) & 0x0FFF);
  uint16_t offTick    = (uint16_t)((onTick + pulseTicks) & 0x0FFF);
  pca9685.setPWM(channel, onTick, offTick);
}

// Waking up after the 30 s idle relax. While relaxed the servos were limp and the body sank a
// little, so every servo is now away from its last angle. Switching all 8 back on in the same
// instant made all 8 motors start at once: a big current spike (it can reset the brain, which
// also drops Bluetooth and Wi-Fi) and a hard jerk on the gears. Instead, switch them back on
// one at a time, 60 ms apart, at their last angles, feet first (they carry the weight).
inline void wakeServosGently() {
  servosRelaxed = false;                                  // first, so nothing below wakes them twice
  pca9685.wakeup();
  static const uint8_t order[8] = {4, 5, 6, 7, 0, 1, 2, 3};   // R4 R3 L3 L4, then the hips
  for (uint8_t k = 0; k < 8; k++) {
    uint8_t ch = order[k];
    int a = constrain(currentServoAngles[ch] + servoSubtrim[ch], servoMinAngle[ch], servoMaxAngle[ch]);
    writePhaseStaggeredUs(ch, map(a, 0, 180, SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US));
    delay(60);
  }
  Serial.println(F("[Power] Servos woken up one by one."));
}

void setServoAngle(uint8_t channel, int angle) {
  if (channel < 8) {
    if (servosRelaxed) wakeServosGently();
    lastActivityMs = millis();
    int safeAngle = constrain(angle, servoMinAngle[channel], servoMaxAngle[channel]);
    currentServoAngles[channel] = safeAngle;
    int adjustedAngle = constrain(safeAngle + servoSubtrim[channel], servoMinAngle[channel], servoMaxAngle[channel]);
    uint16_t pulseUs = map(adjustedAngle, 0, 180, SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
    writePhaseStaggeredUs(channel, pulseUs);
    delayWithFace(motorCurrentDelay);
  }
}

void setServoAngleSync(uint8_t channel, int angle) {
  if (channel < 8) {
    if (servosRelaxed) wakeServosGently();
    lastActivityMs = millis();
    int safeAngle = constrain(angle, servoMinAngle[channel], servoMaxAngle[channel]);
    currentServoAngles[channel] = safeAngle;
    int adjustedAngle = constrain(safeAngle + servoSubtrim[channel], servoMinAngle[channel], servoMaxAngle[channel]);
    uint16_t pulseUs = map(adjustedAngle, 0, 180, SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
    writePhaseStaggeredUs(channel, pulseUs);
  }
}

// Disable PWM on a single channel (e.g., to protect a damaged servo from drawing power)
inline void disableServoChannel(uint8_t channel) {
  if (channel < 8) {
    pca9685.setPWM(channel, 0, 0);
  }
}

// Cut PWM pulses to all 8 servos so their internal H-bridge motors stop drawing holding current
inline void relaxServos() {
  if (servosRelaxed) return;
  for (uint8_t i = 0; i < 8; i++) {
    pca9685.setPWM(i, 0, 0); // Full OFF (0Hz) -> servo motor goes limp / 0mA motor load
  }
  servosRelaxed = true;
  Serial.println("[Power] Servos relaxed (PWM outputs OFF -> 0mA holding current).");
}

// Put the PCA9685 chip itself into hardware oscillator sleep before ESP32 Deep Sleep
inline void sleepServoDriver() {
  relaxServos();
  pca9685.sleep(); // Sets MODE1 SLEEP bit -> stops internal 25MHz oscillator
  Serial.println("[Power] PCA9685 oscillator placed in hardware sleep.");
}

#else
#include <ESP32Servo.h>

// ======================================================================
// --- DIRECT ESP32 GPIO SERVO CONTROLLER ---
// ======================================================================
Servo servos[8];

inline void initServos() {
  // Allocate hardware PWM timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  for (int i = 0; i < 8; i++) {
    servos[i].setPeriodHertz(SERVO_PWM_FREQ_HZ);
    // Standard MG90S / SG90 safe pulse width range: 500us - 2400us
    // (Changed from original 732-2929us which over-drove R3/R4 past 2400us internal stop)
    servos[i].attach(servoPins[i], SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
  }
  delay(10);
  Serial.println("[Servo] Direct ESP32 GPIO PWM initialized (50Hz, 500-2400us)");
}

// Standard staggered servo write (waits motorCurrentDelay ms after each motor
// to prevent high inrush current spikes during large discrete step changes)
void setServoAngle(uint8_t channel, int angle) {
  if (channel < 8) {
    if (servosRelaxed) {
      for (int i = 0; i < 8; i++) {
        servos[i].attach(servoPins[i], SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
      }
      servosRelaxed = false;
    }
    lastActivityMs = millis();
    int safeAngle = constrain(angle, servoMinAngle[channel], servoMaxAngle[channel]);
    currentServoAngles[channel] = safeAngle;
    int adjustedAngle = constrain(safeAngle + servoSubtrim[channel], servoMinAngle[channel], servoMaxAngle[channel]);
    servos[channel].write(adjustedAngle);
    delayWithFace(motorCurrentDelay);
  }
}

// Synchronous non-blocking write for 50Hz CPG sinusoidal trajectory updates.
void setServoAngleSync(uint8_t channel, int angle) {
  if (channel < 8) {
    if (servosRelaxed) {
      for (int i = 0; i < 8; i++) {
        servos[i].attach(servoPins[i], SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
      }
      servosRelaxed = false;
    }
    lastActivityMs = millis();
    int safeAngle = constrain(angle, servoMinAngle[channel], servoMaxAngle[channel]);
    currentServoAngles[channel] = safeAngle;
    int adjustedAngle = constrain(safeAngle + servoSubtrim[channel], servoMinAngle[channel], servoMaxAngle[channel]);
    servos[channel].write(adjustedAngle);
  }
}

inline void disableServoChannel(uint8_t channel) {
  if (channel < 8) {
    servos[channel].detach();
  }
}

inline void relaxServos() {
  if (servosRelaxed) return;
  for (int i = 0; i < 8; i++) {
    servos[i].detach();
  }
  servosRelaxed = true;
  Serial.println("[Power] Direct GPIO servos detached (0mA holding current).");
}

inline void sleepServoDriver() {
  relaxServos();
}
#endif // USE_PCA9685

#endif // SESAME_SERVO_CONTROLLER_H

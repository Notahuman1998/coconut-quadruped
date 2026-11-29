#ifndef SESAME_FALL_RECOVERY_H
#define SESAME_FALL_RECOVERY_H

// ============================================================================
// --- FALL RECOVERY: ON ITS SIDE / BACK -> GET UP BY ITSELF ---
// ============================================================================
// Watches the IMU tilt angle (0 deg = standing, 90 = on its side, 180 = on its
// back). If the robot stays tipped over for FALL_CONFIRM_MS it starts the
// existing self-righting solver ("imu_recover" in sensors/imu-modes.h), which
// tries four leg-lever moves and checks the tilt after each one.
//
//   - Works while idle AND in the middle of a gait (it is polled from loop()
//     and from pressingCheck()).
//   - While idle the robot must also lie STILL, so carrying it around tilted
//     in your hand does not make the legs thrash.
//   - After FALL_MAX_ATTEMPTS failed tries it gives up and relaxes the servos
//     (so they do not overheat). Standing it upright re-arms it.
//
// Needs the MPU6050. The "level" reference is taken at boot, so power the
// robot on while it is standing. Settings: config.h section 8. Serial: "fall on/off".
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "../servo-controller.h"
#include "../imu-sensor.h"
#include "../timed-command.h"

bool fallRecoveryEnabled = FALL_RECOVERY_ENABLED;
uint8_t fallAttempts = 0;      // self-righting tries since it last stood upright
bool fallGaveUp = false;

#ifdef SESAME_SIMULATION

void updateFallRecovery() {}

#else

void updateFallRecovery() {
  if (!fallRecoveryEnabled || !imuConnected) return;

  static unsigned long lastCheckMs = 0, fallenSinceMs = 0, uprightSinceMs = 0;
  unsigned long now = millis();
  if (now - lastCheckMs < 50) return;
  lastCheckMs = now;

  // The solver itself tips the body around on purpose
  if (currentCommand == "imu_recover" || currentCommand.startsWith("sr_")) { fallenSinceMs = 0; return; }

  // Gaits do not all read the IMU, so refresh it here when the last reading is old
  if (micros() - lastImuReadUs > 45000UL) readImuCalibrated();

  // Upright again -> after 2 s re-arm (forget earlier failed attempts)
  if (imuTiltDeg < FALL_UPRIGHT_TILT_DEG) {
    fallenSinceMs = 0;
    if (fallAttempts > 0 || fallGaveUp) {
      if (uprightSinceMs == 0) uprightSinceMs = now;
      if (now - uprightSinceMs > 2000) { fallAttempts = 0; fallGaveUp = false; uprightSinceMs = 0; }
    }
    return;
  }
  uprightSinceMs = 0;
  if (fallGaveUp) return;

  // Idle: must be lying still (not being carried). Mid-gait: the flailing legs shake it, so tilt alone counts.
  float gx = lastRawGx - baseGx, gy = lastRawGy - baseGy, gz = lastRawGz - baseGz;
  float gyroDps = sqrtf(gx * gx + gy * gy + gz * gz);
  bool busy = currentCommand != "";
  bool fallen = imuTiltDeg > FALL_TILT_DEG && (busy || gyroDps < FALL_STILL_DPS);
  if (!fallen) { fallenSinceMs = 0; return; }
  if (fallenSinceMs == 0) { fallenSinceMs = now; return; }
  if (now - fallenSinceMs < FALL_CONFIRM_MS) return;
  fallenSinceMs = 0;

  if (fallAttempts >= FALL_MAX_ATTEMPTS) {
    fallGaveUp = true;
    currentCommand = "";
    relaxServos();
    setFaceWithMode("sad", FACE_ANIM_LOOP);
    Serial.printf("[Fall] Still tipped over (%.0f deg) after %d tries - giving up. Stand me up please!\n",
                  imuTiltDeg, (int)fallAttempts);
    return;
  }

  fallAttempts++;
  Serial.printf("[Fall] Tipped over (%.0f deg, roll %.0f) -> self-righting, try %d/%d\n",
                imuTiltDeg, imuRoll, (int)fallAttempts, (int)FALL_MAX_ATTEMPTS);
  startCommand("imu_recover");   // a running gait sees the new command and exits; loop() then runs the solver
}

#endif // SESAME_SIMULATION

#endif // SESAME_FALL_RECOVERY_H

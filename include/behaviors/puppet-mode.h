#ifndef SESAME_PUPPET_MODE_H
#define SESAME_PUPPET_MODE_H

// ============================================================================
// --- PUPPET MODE ("puppet"): THE ROBOT'S BODY COPIES THE CONTROLLER'S TILT ---
// ============================================================================
// The handheld controller streams its pitch / roll ("LEAN p r" packets, see
// homing.h). While they keep arriving, the robot leans its body the same way:
// tilt the controller forward -> nose down, tilt it right -> right side down.
// The command ends by itself ~0.7 s after the packets stop.
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "../movement-sequences.h"

float puppetTargetPitch = 0.0f;   // degrees, + = nose down
float puppetTargetRoll = 0.0f;    // degrees, + = right side down

#ifdef SESAME_SIMULATION
inline void runPuppetMode() { currentCommand = ""; }
#else

inline void runPuppetMode() {
  Serial.println(F("PUPPET MODE (body follows the controller)"));
  setFaceWithMode("excited", FACE_ANIM_LOOP);
  float pitch = 0.0f, roll = 0.0f;
  const float noLift[4] = {0, 0, 0, 0};
  while (currentCommand == "puppet") {
    pitch += 0.25f * (constrain(puppetTargetPitch, -PUPPET_MAX_TILT_DEG, PUPPET_MAX_TILT_DEG) - pitch);
    roll  += 0.25f * (constrain(puppetTargetRoll,  -PUPPET_MAX_TILT_DEG, PUPPET_MAX_TILT_DEG) - roll);
    float p = PUPPET_GAIN * pitch, r = PUPPET_GAIN * roll;
    const float base = 18.0f;                       // slight crouch so there is room to lean both ways
    const float crouch[4] = {constrain(base + p + r, 0.0f, 44.0f),   // front-right
                             constrain(base + p - r, 0.0f, 44.0f),   // front-left
                             constrain(base - p + r, 0.0f, 44.0f),   // rear-right
                             constrain(base - p - r, 0.0f, 44.0f)};  // rear-left
    applyCpgFramePerLeg(0.0f, GV_PHI_ALL, GV_DIR_NONE, 0.0f, noLift, crouch);
    if (!pressingCheck("puppet", CPG_DT_MS)) return;
  }
  runStandPose(1);
}

#endif // SESAME_SIMULATION
#endif // SESAME_PUPPET_MODE_H

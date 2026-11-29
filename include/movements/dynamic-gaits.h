#ifndef SESAME_DYNAMIC_GAITS_H
#define SESAME_DYNAMIC_GAITS_H

#include "movement-common.h"
#include "static-poses.h"

// ============================================================================
// --- DYNAMIC LOCOMOTION & TRAVELING GAITS (FLOOR TRANSLATION / ROTATION) ---
// ============================================================================
// All functions in this file propel or turn Sesame across the floor (via discrete
// keyframes or 50Hz Sinusoidal CPG waves) and automatically return the legs to
// the neutral standing posture (runStandPose(1)) when finished.

inline void runSwimPose() {
  Serial.println(F("SWIM"));
  setFaceWithMode("swim", FACE_ANIM_ONCE);
  const int swimRest[8] = {90, 90, 90, 90, 90, 90, 90, 90};
  smoothMoveServosTo(swimRest, 750);
  for (int i = 0; i < 4; i++) {
    setServoAngle(R1, 135); setServoAngle(R2, 45);
    setServoAngle(L1, 45); setServoAngle(L2, 135);
    delayWithFace(400);
    setServoAngle(R1, 90); setServoAngle(R2, 90);
    setServoAngle(L1, 90); setServoAngle(L2, 90);
    delayWithFace(400);
  }
  runStandPose(1);
  if (currentCommand == "swim") currentCommand = "";
}

inline void runWormPose() {
  Serial.println(F("WORM"));
  setFaceWithMode("worm", FACE_ANIM_ONCE);
  runStandPose(0);
  delayWithFace(200);
  const int wormStart[8] = {180, 0, 0, 180, 90, 90, 90, 90};
  smoothMoveServosTo(wormStart, 700);
  delayWithFace(200);
  for (int i = 0; i < 5; i++) {
    setServoAngle(R3, 45); setServoAngle(L3, 135); setServoAngle(R4, 45); setServoAngle(L4, 135);
    delayWithFace(300);
    setServoAngle(R3, 135); setServoAngle(L3, 45); setServoAngle(R4, 135); setServoAngle(L4, 45);
    delayWithFace(300);
  }
  runStandPose(1);
  if (currentCommand == "worm") currentCommand = "";
}

inline void runCrabPose() {
  Serial.println(F("CRAB"));
  setFaceWithMode("crab", FACE_ANIM_ONCE);
  runStandPose(0);
  delayWithFace(200);
  setServoAngle(R1, 90); setServoAngle(R2, 90); setServoAngle(L1, 90); setServoAngle(L2, 90);
  setServoAngle(R4, 0); setServoAngle(R3, 180); setServoAngle(L3, 45); setServoAngle(L4, 135);
  for (int i = 0; i < 5; i++) {
    setServoAngle(R4, 45); setServoAngle(R3, 135); setServoAngle(L3, 0); setServoAngle(L4, 180);
    delayWithFace(300);
    setServoAngle(R4, 0); setServoAngle(R3, 180); setServoAngle(L3, 45); setServoAngle(L4, 135);
    delayWithFace(300);
  }
  runStandPose(1);
  if (currentCommand == "crab") currentCommand = "";
}

// --- STANDARD KEYFRAME DIRECTIONAL GAITS ---
inline void runWalkPose() {
  Serial.println(F("WALK FWD"));
  setFaceWithMode("walk", FACE_ANIM_ONCE);
  setServoAngle(R3, 135); setServoAngle(L3, 45);
  setServoAngle(R2, 100); setServoAngle(L1, 25);
  if (!pressingCheck("forward", frameDelay)) return;

  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(R3, 135); setServoAngle(L3, 0);
    if (!pressingCheck("forward", frameDelay)) return;
    setServoAngle(L4, 135); setServoAngle(L2, 90);
    setServoAngle(R4, 0); setServoAngle(R1, 180);
    if (!pressingCheck("forward", frameDelay)) return;
    setServoAngle(R2, 45); setServoAngle(L1, 90);
    if (!pressingCheck("forward", frameDelay)) return;
    setServoAngle(R4, 45); setServoAngle(L4, 180);
    if (!pressingCheck("forward", frameDelay)) return;
    setServoAngle(R3, 180); setServoAngle(L3, 45);
    setServoAngle(R2, 90); setServoAngle(L1, 0);
    if (!pressingCheck("forward", frameDelay)) return;
    setServoAngle(L2, 135); setServoAngle(R1, 90);
    if (!pressingCheck("forward", frameDelay)) return;
  }
  runStandPose(1);
}

inline void runWalkBackward() {
  Serial.println(F("WALK BACK (50Hz Smooth CPG Reverse)"));
  setFaceWithMode("walk", FACE_ANIM_LOOP);

  const float phi[4]          = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float hipCenter[4]    = {135.0f, 45.0f,  45.0f,  135.0f};
  const float hipFwdSign[4]   = { +1.0f, -1.0f,  +1.0f,   -1.0f};
  const float footGround[4]   = {180.0f,  0.0f,   0.0f,  180.0f};
  const float footLiftSign[4] = { -1.0f, +1.0f,  +1.0f,   -1.0f};
  const uint8_t hipChannel[4]  = {R1, L1, R2, L2};
  const uint8_t footChannel[4] = {R3, L3, R4, L4};

  float phase = 0.0f;
  const float freqHz = 2.0f;
  const int dtMs = 20; // 50Hz update

  while (currentCommand == "backward") {
    for (int leg = 0; leg < 4; leg++) {
      float legPhase = phase + phi[leg];
      // Reverse direction (-1.0f) swings hip backward while foot lifts (cos > 0)
      float hipSwing = -1.0f * 34.0f * sinf(legPhase);
      int hipAngle = (int)roundf(hipCenter[leg] + hipFwdSign[leg] * hipSwing);
      float c = cosf(legPhase);
      float lift = (c > 0.0f) ? (48.0f * c) : 0.0f;
      int footAngle = (int)roundf(footGround[leg] + footLiftSign[leg] * lift);
      setServoAngleSync(hipChannel[leg], hipAngle);
      setServoAngleSync(footChannel[leg], footAngle);
    }
    if (!pressingCheck("backward", dtMs)) return;
    phase += 2.0f * (float)M_PI * freqHz * (dtMs / 1000.0f);
    if (phase > 200.0f * (float)M_PI) phase -= 200.0f * (float)M_PI;
  }
  runStandPose(1);
  /* Legacy discrete keyframe backward gait preserved for reference:
  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(R3, 135); setServoAngle(L3, 0);
    if (!pressingCheck("backward", frameDelay)) return;
    setServoAngle(L4, 135); setServoAngle(L2, 135);
    setServoAngle(R4, 0); setServoAngle(R1, 90);
    if (!pressingCheck("backward", frameDelay)) return;
    setServoAngle(R2, 90); setServoAngle(L1, 0);
    if (!pressingCheck("backward", frameDelay)) return;
    setServoAngle(R4, 45); setServoAngle(L4, 180);
    if (!pressingCheck("backward", frameDelay)) return;
    setServoAngle(R3, 180); setServoAngle(L3, 45);
    setServoAngle(R2, 45); setServoAngle(L1, 90);
    if (!pressingCheck("backward", frameDelay)) return;
    setServoAngle(L2, 90); setServoAngle(R1, 180);
    if (!pressingCheck("backward", frameDelay)) return;
  }
  */
}

inline void runTurnLeft() {
  Serial.println(F("TURN LEFT"));
  setFaceWithMode("walk", FACE_ANIM_ONCE);
  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(R3, 135); setServoAngle(L4, 135);
    if (!pressingCheck("left", frameDelay)) return;
    setServoAngle(R1, 180); setServoAngle(L2, 180);
    if (!pressingCheck("left", frameDelay)) return;
    setServoAngle(R3, 180); setServoAngle(L4, 180);
    if (!pressingCheck("left", frameDelay)) return;
    setServoAngle(R1, 135); setServoAngle(L2, 135);
    if (!pressingCheck("left", frameDelay)) return;

    setServoAngle(R4, 45); setServoAngle(L3, 45);
    if (!pressingCheck("left", frameDelay)) return;
    setServoAngle(R2, 90); setServoAngle(L1, 90);
    if (!pressingCheck("left", frameDelay)) return;
    setServoAngle(R4, 0); setServoAngle(L3, 0);
    if (!pressingCheck("left", frameDelay)) return;
    setServoAngle(R2, 45); setServoAngle(L1, 45);
    if (!pressingCheck("left", frameDelay)) return;
  }
  runStandPose(1);
}

inline void runTurnRight() {
  Serial.println(F("TURN RIGHT"));
  setFaceWithMode("walk", FACE_ANIM_ONCE);
  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(R4, 45); setServoAngle(L3, 45);
    if (!pressingCheck("right", frameDelay)) return;
    setServoAngle(R2, 0); setServoAngle(L1, 0);
    if (!pressingCheck("right", frameDelay)) return;
    setServoAngle(R4, 0); setServoAngle(L3, 0);
    if (!pressingCheck("right", frameDelay)) return;
    setServoAngle(R2, 45); setServoAngle(L1, 45);
    if (!pressingCheck("right", frameDelay)) return;

    setServoAngle(R3, 135); setServoAngle(L4, 135);
    if (!pressingCheck("right", frameDelay)) return;
    setServoAngle(R1, 90); setServoAngle(L2, 90);
    if (!pressingCheck("right", frameDelay)) return;
    setServoAngle(R3, 180); setServoAngle(L4, 180);
    if (!pressingCheck("right", frameDelay)) return;
    setServoAngle(R1, 135); setServoAngle(L2, 135);
    if (!pressingCheck("right", frameDelay)) return;
  }
  runStandPose(1);
}

// --- QUADRUPED KEYFRAME GAITS ---
inline void runTrotGait() {
  Serial.println(F("TROT"));
  setFaceWithMode("walk", FACE_ANIM_LOOP);
  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(R3, 130); setServoAngle(L4, 130);
    setServoAngle(R1, 175); setServoAngle(L2, 95);
    setServoAngle(L1, 80);  setServoAngle(R2, 10);
    if (!pressingCheck("trot", frameDelay)) return;

    setServoAngle(R3, 180); setServoAngle(L4, 180);
    if (!pressingCheck("trot", frameDelay / 2)) return;

    setServoAngle(L3, 50);  setServoAngle(R4, 50);
    setServoAngle(L1, 5);   setServoAngle(R2, 85);
    setServoAngle(R1, 100); setServoAngle(L2, 170);
    if (!pressingCheck("trot", frameDelay)) return;

    setServoAngle(L3, 0);   setServoAngle(R4, 0);
    if (!pressingCheck("trot", frameDelay / 2)) return;
  }
  runStandPose(1);
  if (currentCommand == "trot") currentCommand = "";
}

inline void runBoundGait() {
  Serial.println(F("BOUND"));
  setFaceWithMode("excited", FACE_ANIM_LOOP);
  runStandPose(0);
  delayWithFace(120);

  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(R3, 125); setServoAngle(L3, 55);
    setServoAngle(R1, 175); setServoAngle(L1, 5);
    setServoAngle(R2, 10);  setServoAngle(L2, 170);
    if (!pressingCheck("bound", frameDelay)) return;

    setServoAngle(R3, 180); setServoAngle(L3, 0);
    setServoAngle(R4, 55);  setServoAngle(L4, 125);
    if (!pressingCheck("bound", frameDelay)) return;

    setServoAngle(R1, 105); setServoAngle(L1, 75);
    setServoAngle(R2, 85);  setServoAngle(L2, 95);
    if (!pressingCheck("bound", frameDelay)) return;

    setServoAngle(R4, 0);   setServoAngle(L4, 180);
    if (!pressingCheck("bound", frameDelay / 2)) return;
  }
  runStandPose(1);
  if (currentCommand == "bound") currentCommand = "";
}

inline void runPaceGait() {
  Serial.println(F("PACE"));
  setFaceWithMode("walk", FACE_ANIM_LOOP);
  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(R3, 130); setServoAngle(R4, 50);
    setServoAngle(R1, 175); setServoAngle(R2, 85);
    setServoAngle(L1, 80);  setServoAngle(L2, 170);
    if (!pressingCheck("pace", frameDelay)) return;

    setServoAngle(R3, 180); setServoAngle(R4, 0);
    if (!pressingCheck("pace", frameDelay / 2)) return;

    setServoAngle(L3, 50);  setServoAngle(L4, 130);
    setServoAngle(L1, 5);   setServoAngle(L2, 95);
    setServoAngle(R1, 100); setServoAngle(R2, 10);
    if (!pressingCheck("pace", frameDelay)) return;

    setServoAngle(L3, 0);   setServoAngle(L4, 180);
    if (!pressingCheck("pace", frameDelay / 2)) return;
  }
  runStandPose(1);
  if (currentCommand == "pace") currentCommand = "";
}

inline void runCrawlGait() {
  Serial.println(F("CRAWL"));
  setFaceWithMode("thinking", FACE_ANIM_LOOP);
  runStandPose(0);
  delayWithFace(120);

  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(L4, 105);
    if (!pressingCheck("crawl", frameDelay / 2)) return;
    setServoAngle(L2, 90);
    if (!pressingCheck("crawl", frameDelay)) return;
    setServoAngle(L4, 180);
    if (!pressingCheck("crawl", frameDelay / 2)) return;

    setServoAngle(L3, 75);
    if (!pressingCheck("crawl", frameDelay / 2)) return;
    setServoAngle(L1, 0);
    if (!pressingCheck("crawl", frameDelay)) return;
    setServoAngle(L3, 0);
    if (!pressingCheck("crawl", frameDelay / 2)) return;

    setServoAngle(L2, 145); setServoAngle(L1, 55);
    setServoAngle(R2, 10);  setServoAngle(R1, 105);
    if (!pressingCheck("crawl", frameDelay)) return;

    setServoAngle(R4, 75);
    if (!pressingCheck("crawl", frameDelay / 2)) return;
    setServoAngle(R2, 90);
    if (!pressingCheck("crawl", frameDelay)) return;
    setServoAngle(R4, 0);
    if (!pressingCheck("crawl", frameDelay / 2)) return;

    setServoAngle(R3, 105);
    if (!pressingCheck("crawl", frameDelay / 2)) return;
    setServoAngle(R1, 180);
    if (!pressingCheck("crawl", frameDelay)) return;
    setServoAngle(R3, 180);
    if (!pressingCheck("crawl", frameDelay / 2)) return;

    setServoAngle(R2, 35);  setServoAngle(R1, 125);
    setServoAngle(L2, 170); setServoAngle(L1, 80);
    if (!pressingCheck("crawl", frameDelay)) return;
  }
  runStandPose(1);
  if (currentCommand == "crawl") currentCommand = "";
}

inline void runStrafeLeft() {
  Serial.println(F("STRAFE LEFT"));
  setFaceWithMode("crab", FACE_ANIM_LOOP);
  setServoAngle(R1, 90); setServoAngle(R2, 90);
  setServoAngle(L1, 90); setServoAngle(L2, 90);
  delayWithFace(120);

  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(L3, 55);  setServoAngle(L4, 125);
    setServoAngle(R3, 140); setServoAngle(R4, 40);
    if (!pressingCheck("strafe_left", frameDelay)) return;

    setServoAngle(L3, 0);   setServoAngle(L4, 180);
    setServoAngle(R3, 180); setServoAngle(R4, 0);
    if (!pressingCheck("strafe_left", frameDelay)) return;
  }
  runStandPose(1);
  if (currentCommand == "strafe_left") currentCommand = "";
}

inline void runStrafeRight() {
  Serial.println(F("STRAFE RIGHT"));
  setFaceWithMode("crab", FACE_ANIM_LOOP);
  setServoAngle(R1, 90); setServoAngle(R2, 90);
  setServoAngle(L1, 90); setServoAngle(L2, 90);
  delayWithFace(120);

  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(R3, 125); setServoAngle(R4, 55);
    setServoAngle(L3, 40);  setServoAngle(L4, 140);
    if (!pressingCheck("strafe_right", frameDelay)) return;

    setServoAngle(R3, 180); setServoAngle(R4, 0);
    setServoAngle(L3, 0);   setServoAngle(L4, 180);
    if (!pressingCheck("strafe_right", frameDelay)) return;
  }
  runStandPose(1);
  if (currentCommand == "strafe_right") currentCommand = "";
}

inline void runMoonwalk() {
  Serial.println(F("MOONWALK"));
  setFaceWithMode("dance", FACE_ANIM_LOOP);
  runStandPose(0);
  delayWithFace(150);

  for (int i = 0; i < 4; i++) {
    setServoAngle(R3, 135); setServoAngle(L4, 135);
    setServoAngle(L1, 85);  setServoAngle(R2, 5);
    setServoAngle(R1, 175); setServoAngle(L2, 95);
    if (!pressingCheck("moonwalk", frameDelay * 2)) return;

    setServoAngle(R3, 180); setServoAngle(L4, 180);
    setServoAngle(L3, 45);  setServoAngle(R4, 45);
    setServoAngle(R1, 95);  setServoAngle(L2, 175);
    setServoAngle(L1, 5);   setServoAngle(R2, 85);
    if (!pressingCheck("moonwalk", frameDelay * 2)) return;

    setServoAngle(L3, 0);   setServoAngle(R4, 0);
    delayWithFace(100);
  }
  runStandPose(1);
  if (currentCommand == "moonwalk") currentCommand = "";
}

inline void runProwlGait() {
  Serial.println(F("PROWL"));
  setFaceWithMode("thinking", FACE_ANIM_LOOP);
  setServoAngle(R3, 125); setServoAngle(L3, 55);
  setServoAngle(R4, 55);  setServoAngle(L4, 125);
  setServoAngle(R1, 135); setServoAngle(L1, 45);
  setServoAngle(R2, 45);  setServoAngle(L2, 135);
  delayWithFace(250);

  for (int i = 0; i < walkCycles; i++) {
    setServoAngle(R3, 100); setServoAngle(L4, 100);
    delayWithFace(90);
    setServoAngle(R1, 175); setServoAngle(L2, 95);
    setServoAngle(L1, 75);  setServoAngle(R2, 15);
    if (!pressingCheck("prowl", frameDelay)) return;
    setServoAngle(R3, 125); setServoAngle(L4, 125);
    delayWithFace(120);

    setServoAngle(L3, 80);  setServoAngle(R4, 80);
    delayWithFace(90);
    setServoAngle(L1, 5);   setServoAngle(R2, 85);
    setServoAngle(R1, 105); setServoAngle(L2, 165);
    if (!pressingCheck("prowl", frameDelay)) return;
    setServoAngle(L3, 55);  setServoAngle(R4, 55);
    delayWithFace(120);
  }
  runStandPose(1);
  if (currentCommand == "prowl") currentCommand = "";
}

// ============================================================================
// --- 50Hz SINUSOIDAL CPG (CENTRAL PATTERN GENERATOR) LOCOMOTION ENGINE ---
// ============================================================================
static const int CPG_DT_MS = 20; // 20ms frame period = 50 Hz update rate

// Speed factor for the gaits the controller drives ("DRIVE <gait> <percent>", used by SHOUT mode).
// It only counts for 1 second after it was set, so every other way of starting a gait is normal speed.
float driveSpeedScale = 1.0f;
unsigned long driveSpeedSetMs = 0;
inline float driveSpeed() { return (driveSpeedSetMs != 0 && millis() - driveSpeedSetMs < 1000UL) ? driveSpeedScale : 1.0f; }

inline void applyCpgFrame(
  float basePhase,
  const float phi[4],
  const float dir[4],
  float hipAmp,
  float liftAmp,
  float crouchOff = 0.0f
) {
  const float hipCenter[4]    = {135.0f, 45.0f,  45.0f,  135.0f};
  const float hipFwdSign[4]   = { +1.0f, -1.0f,  +1.0f,   -1.0f};
  const float footGround[4]   = {180.0f,  0.0f,   0.0f,  180.0f};
  const float footLiftSign[4] = { -1.0f, +1.0f,  +1.0f,   -1.0f};

  const uint8_t hipChannel[4]  = {R1, L1, R2, L2};
  const uint8_t footChannel[4] = {R3, L3, R4, L4};

  for (int leg = 0; leg < 4; leg++) {
    float legPhase = basePhase + phi[leg];
    float hipSwing = dir[leg] * hipAmp * sinf(legPhase);
    int hipAngle = (int)roundf(hipCenter[leg] + hipFwdSign[leg] * hipSwing);

    float c = cosf(legPhase);
    float lift = (c > 0.0f) ? (liftAmp * c) : 0.0f;
    int footAngle = (int)roundf(footGround[leg] + footLiftSign[leg] * (crouchOff + lift));

    setServoAngleSync(hipChannel[leg], hipAngle);
    setServoAngleSync(footChannel[leg], footAngle);
  }
}

inline void runCpgTrotGait() {
  Serial.println(F("CPG TROT"));
  setFaceWithMode("walk", FACE_ANIM_LOOP);

  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float dir[4] = {1.0f, 1.0f, 1.0f, 1.0f};

  float phase = 0.0f;
  float freqHz = 2.0f;
  int totalFrames = walkCycles * 25;

  for (int f = 0; f < totalFrames; f++) {
    applyCpgFrame(phase, phi, dir, 34.0f, 48.0f, 0.0f);
    if (!pressingCheck("cpg_trot", CPG_DT_MS)) return;
    phase += 2.0f * (float)M_PI * freqHz * driveSpeed() * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "cpg_trot") currentCommand = "";
}

// 50Hz Sinusoidal CPG Reverse Trot ("cpg_rev"):
// Reverses the hip swing direction (dir = -1.0) while lifting feet on the backward swing,
// giving silky-smooth 50Hz reverse locomotion without discrete keyframe jerks!
inline void runCpgReverseGait() {
  Serial.println(F("CPG REVERSE TROT (50Hz Smooth Reverse)"));
  setFaceWithMode("walk", FACE_ANIM_LOOP);

  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float dir[4] = {-1.0f, -1.0f, -1.0f, -1.0f};

  float phase = 0.0f;
  const float freqHz = 2.0f;

  while (currentCommand == "cpg_rev") {
    applyCpgFrame(phase, phi, dir, 34.0f, 48.0f, 0.0f);
    if (!pressingCheck("cpg_rev", CPG_DT_MS)) return;
    phase += 2.0f * (float)M_PI * freqHz * driveSpeed() * (CPG_DT_MS / 1000.0f);
    if (phase > 200.0f * (float)M_PI) phase -= 200.0f * (float)M_PI;
  }
  runStandPose(1);
}

inline void runLionSprintGait() {
  Serial.println(F("LION HUNT SPRINT"));
  setFaceWithMode("angry", FACE_ANIM_LOOP);

  for (int step = 0; step <= 15; step++) {
    float t = step / 15.0f;
    int crouch = (int)(45.0f * t);
    setServoAngleSync(R3, 180 - crouch);
    setServoAngleSync(L3, 0   + crouch);
    setServoAngleSync(R4, 0   + (int)(25.0f * t));
    setServoAngleSync(L4, 180 - (int)(25.0f * t));
    setServoAngleSync(R1, 135 - (int)(25.0f * t));
    setServoAngleSync(L1, 45  + (int)(25.0f * t));
    setServoAngleSync(R2, 45  - (int)(30.0f * t));
    setServoAngleSync(L2, 135 + (int)(30.0f * t));
    if (!pressingCheck("lion", CPG_DT_MS)) return;
  }
  if (!pressingCheck("lion", 250)) return;

  const float phi[4] = {0.0f, 0.30f * (float)M_PI, 1.30f * (float)M_PI, (float)M_PI};
  const float dir[4] = {1.0f, 1.0f, 1.0f, 1.0f};

  float phase = 0.0f;
  int totalFrames = walkCycles * 28;

  for (int f = 0; f < totalFrames; f++) {
    float progress = (float)f / (float)totalFrames;
    float freqHz = 1.2f + 2.2f * progress;
    float hipAmp  = 26.0f + 16.0f * progress;
    float liftAmp = 45.0f + 15.0f * progress;
    float crouchOff = 35.0f * (1.0f - 0.75f * progress);

    applyCpgFrame(phase, phi, dir, hipAmp, liftAmp, crouchOff);
    if (!pressingCheck("lion", CPG_DT_MS)) return;

    phase += 2.0f * (float)M_PI * freqHz * (CPG_DT_MS / 1000.0f);
  }

  runStandPose(1);
  if (currentCommand == "lion") currentCommand = "";
}

inline void runSpinLeft() {
  Serial.println(F("SPIN LEFT (CCW CENTER ROTATION)"));
  setFaceWithMode("walk", FACE_ANIM_LOOP);

  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float dir[4] = {+1.0f, -1.0f, +1.0f, -1.0f};

  float phase = 0.0f;
  float freqHz = 2.2f;
  int totalFrames = walkCycles * 22;

  for (int f = 0; f < totalFrames; f++) {
    applyCpgFrame(phase, phi, dir, 36.0f, 48.0f, 0.0f);
    if (!pressingCheck("spin_left", CPG_DT_MS)) return;
    phase += 2.0f * (float)M_PI * freqHz * driveSpeed() * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "spin_left") currentCommand = "";
}

inline void runSpinRight() {
  Serial.println(F("SPIN RIGHT (CW CENTER ROTATION)"));
  setFaceWithMode("walk", FACE_ANIM_LOOP);

  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float dir[4] = {-1.0f, +1.0f, -1.0f, +1.0f};

  float phase = 0.0f;
  float freqHz = 2.2f;
  int totalFrames = walkCycles * 22;

  for (int f = 0; f < totalFrames; f++) {
    applyCpgFrame(phase, phi, dir, 36.0f, 48.0f, 0.0f);
    if (!pressingCheck("spin_right", CPG_DT_MS)) return;
    phase += 2.0f * (float)M_PI * freqHz * driveSpeed() * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "spin_right") currentCommand = "";
}

inline void runVortexSpin() {
  Serial.println(F("VORTEX SPIN"));
  setFaceWithMode("excited", FACE_ANIM_LOOP);

  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float dir[4] = {+1.0f, -1.0f, +1.0f, -1.0f};

  float phase = 0.0f;
  int totalFrames = walkCycles * 26;

  for (int f = 0; f < totalFrames; f++) {
    float progress = (float)f / (float)totalFrames;
    float freqHz = 1.4f + 2.0f * progress;
    float hipAmp = 28.0f + 12.0f * progress;
    applyCpgFrame(phase, phi, dir, hipAmp, 50.0f, 10.0f);
    if (!pressingCheck("vortex", CPG_DT_MS)) return;
    phase += 2.0f * (float)M_PI * freqHz * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "vortex") currentCommand = "";
}

// ============================================================================
// --- 3 NEW FUN 50Hz DYNAMIC GAITS (FIGURE-8 DRIFT, SHADOW BOXER, DINO STOMP) ---
// ============================================================================

// 1. Figure-8 Drift Weave ("figure8"):
//    50Hz CPG Trot that smoothly modulates Left vs. Right stride with a slow sine
//    wave while banking its body roll into each turn like a slalom skier / drift car!
inline void runFigure8Gait() {
  Serial.println(F("FIGURE-8 DRIFT WEAVE (50Hz Slalom CPG)"));
  setFaceWithMode("excited", FACE_ANIM_LOOP);

  const float phi[4]          = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float hipBase[4]      = {135.0f, 45.0f, 45.0f, 135.0f};
  const float hipFwdSign[4]   = { +1.0f, -1.0f, +1.0f,  -1.0f};
  const float footGround[4]   = {180.0f,  0.0f,  0.0f, 180.0f};
  const float footLiftSign[4] = { -1.0f, +1.0f, +1.0f,  -1.0f};
  const uint8_t hipCh[4]      = {R1, L1, R2, L2};
  const uint8_t footCh[4]     = {R3, L3, R4, L4};

  float phase = 0.0f;
  float slalomPhase = 0.0f;
  const float freqHz = 2.2f;
  int totalFrames = walkCycles * 32;

  for (int f = 0; f < totalFrames; f++) {
    // Slow sinusoidal steering wave (-0.65 to +0.65) + matching body bank roll
    float steer = 0.65f * sinf(slalomPhase);
    float leftScale  = constrain(1.0f - steer, 0.25f, 1.45f);
    float rightScale = constrain(1.0f + steer, 0.25f, 1.45f);
    const float dir[4] = {rightScale, leftScale, rightScale, leftScale};

    // Bank into the turn: when turning left (steer > 0), crouch left legs slightly
    float leftCrouch  = (steer > 0.0f) ? (18.0f * steer) : 0.0f;
    float rightCrouch = (steer < 0.0f) ? (-18.0f * steer) : 0.0f;
    const float crouch[4] = {rightCrouch, leftCrouch, rightCrouch, leftCrouch};

    for (int leg = 0; leg < 4; leg++) {
      float legPhase = phase + phi[leg];
      int hipAngle = (int)roundf(hipBase[leg] + dir[leg] * hipFwdSign[leg] * 34.0f * sinf(legPhase));
      float c = cosf(legPhase);
      float lift = (c > 0.0f) ? (48.0f * c) : 0.0f;
      int footAngle = (int)roundf(footGround[leg] + footLiftSign[leg] * (crouch[leg] + lift));
      setServoAngleSync(hipCh[leg], hipAngle);
      setServoAngleSync(footCh[leg], footAngle);
    }

    if (!pressingCheck("figure8", CPG_DT_MS)) return;
    phase += 2.0f * (float)M_PI * freqHz * (CPG_DT_MS / 1000.0f);
    slalomPhase += 2.0f * (float)M_PI * 0.35f * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "figure8") currentCommand = "";
}

// 2. Shadow Boxer ("boxing"):
//    Crouches rear legs into a wide fighter stance, sways torso side-to-side at 50Hz,
//    and throws rapid alternating Left-Jab / Right-Cross / Duck-and-Weave combos!
inline void runShadowBoxerGait() {
  Serial.println(F("SHADOW BOXER COMBO (50Hz Fighter Stance)"));
  setFaceWithMode("angry", FACE_ANIM_LOOP);

  // Enter wide rear-planted fighter stance
  const int fighterStance[8] = {135, 35, 45, 145, 25, 95, 85, 155};
  smoothMoveServosTo(fighterStance, 350);

  float t = 0.0f;
  int totalFrames = walkCycles * 24;
  for (int f = 0; f < totalFrames; f++) {
    // Rhythmic side-to-side fighter bob & weave on rear legs (R2/R4 and L2/L4)
    float weave = sinf(t * 3.5f);
    int r2 = (int)roundf(35.0f  + 14.0f * weave);
    int l2 = (int)roundf(145.0f + 14.0f * weave);
    int r4 = (int)roundf(28.0f  + 14.0f * fabsf(weave));
    int l4 = (int)roundf(152.0f - 14.0f * fabsf(weave));

    // Rapid alternating Left Jab (L1/L3) & Right Cross (R1/R3)
    float punchWave = sinf(t * 7.5f);
    float rightJab  = (punchWave > 0.0f) ? punchWave : 0.0f;
    float leftJab   = (punchWave < 0.0f) ? -punchWave : 0.0f;

    // Respect 90° Hat Clamp: R1 stays in [95..175], L1 stays in [5..85]
    int r1 = (int)roundf(115.0f + 56.0f * rightJab);
    int r3 = (int)roundf(75.0f  + 65.0f * rightJab);
    int l1 = (int)roundf(65.0f  - 56.0f * leftJab);
    int l3 = (int)roundf(105.0f - 65.0f * leftJab);

    setServoAngleSync(R1, r1);
    setServoAngleSync(R2, r2);
    setServoAngleSync(L1, l1);
    setServoAngleSync(L2, l2);
    setServoAngleSync(R4, r4);
    setServoAngleSync(R3, r3);
    setServoAngleSync(L3, l3);
    setServoAngleSync(L4, l4);

    if (!pressingCheck("boxing", CPG_DT_MS)) return;
    t += (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "boxing") currentCommand = "";
}

// 3. T-Rex Dino Stomp ("stomp"):
//    Heavy dramatic monster walk that rolls the body weight onto the stance side,
//    raises the swing legs extra high (64°), pauses briefly at apex, and stomps down!
inline void runDinoStompGait() {
  Serial.println(F("T-REX DINO STOMP (50Hz Heavy Monster Gait)"));
  setFaceWithMode("angry", FACE_ANIM_LOOP);

  const float phi[4]          = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float hipBase[4]      = {135.0f, 45.0f, 45.0f, 135.0f};
  const float hipFwdSign[4]   = { +1.0f, -1.0f, +1.0f,  -1.0f};
  const float footGround[4]   = {180.0f,  0.0f,  0.0f, 180.0f};
  const float footLiftSign[4] = { -1.0f, +1.0f, +1.0f,  -1.0f};
  const uint8_t hipCh[4]      = {R1, L1, R2, L2};
  const uint8_t footCh[4]     = {R3, L3, R4, L4};

  float phase = 0.0f;
  const float freqHz = 1.35f; // Slower, heavier monster cadence
  int totalFrames = walkCycles * 28;

  for (int f = 0; f < totalFrames; f++) {
    // Dramatic sideways body roll swagger synchronized with stomp phase
    float swagger = 16.0f * cosf(phase);
    float crouch[4] = {
      constrain(10.0f - swagger, 0.0f, 28.0f),
      constrain(10.0f + swagger, 0.0f, 28.0f),
      constrain(10.0f + swagger, 0.0f, 28.0f),
      constrain(10.0f - swagger, 0.0f, 28.0f)
    };

    for (int leg = 0; leg < 4; leg++) {
      float legPhase = phase + phi[leg];
      // Sharper, punchier stomp profile using sin + 0.25*sin(2*phase)
      float s = sinf(legPhase) + 0.22f * sinf(2.0f * legPhase);
      int hipAngle = (int)roundf(hipBase[leg] + hipFwdSign[leg] * 35.0f * constrain(s, -1.0f, 1.0f));

      float c = cosf(legPhase);
      // High knee lift (64°) with fast stomp touchdown
      float lift = (c > 0.0f) ? (64.0f * sqrtf(c)) : 0.0f;
      int footAngle = (int)roundf(footGround[leg] + footLiftSign[leg] * (crouch[leg] + lift));

      setServoAngleSync(hipCh[leg], hipAngle);
      setServoAngleSync(footCh[leg], footAngle);
    }

    if (!pressingCheck("stomp", CPG_DT_MS)) return;
    phase += 2.0f * (float)M_PI * freqHz * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "stomp") currentCommand = "";
}

// 4. Tipsy Drunk Walk ("drunk"):
//    50Hz organic stumbling gait combining:
//      (a) Unpredictable two-tone yaw weave (staggers left, then over-corrects right),
//      (b) Heavy drunken torso roll & pitch wobble,
//      (c) Lurching cadence modulation (hurried tipsy shuffle -> sudden hesitation),
//      (d) Periodic front-knee "hiccup dip" before recovering balance!
inline void runDrunkGait() {
  Serial.println(F("DRUNK WALK (50Hz Tipsy Stumble & Weave)"));
  setFaceWithMode("dizzy", FACE_ANIM_LOOP);

  const float phi[4]          = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float hipBase[4]      = {135.0f, 45.0f, 45.0f, 135.0f};
  const float hipFwdSign[4]   = { +1.0f, -1.0f, +1.0f,  -1.0f};
  const float footGround[4]   = {180.0f,  0.0f,  0.0f, 180.0f};
  const float footLiftSign[4] = { -1.0f, +1.0f, +1.0f,  -1.0f};
  const uint8_t hipCh[4]      = {R1, L1, R2, L2};
  const uint8_t footCh[4]     = {R3, L3, R4, L4};

  float phase = 0.0f;
  float t = 0.0f;
  int totalFrames = walkCycles * 36;

  for (int f = 0; f < totalFrames; f++) {
    // 1. Chaotic weaving left/right steering (-0.85 to +0.85)
    float weave = 0.55f * sinf(t * 1.35f) + 0.35f * cosf(t * 2.45f);
    float leftScale  = constrain(1.0f - weave, 0.15f, 1.45f);
    float rightScale = constrain(1.0f + weave, 0.15f, 1.45f);
    const float dir[4] = {rightScale, leftScale, rightScale, leftScale};

    // 2. Drunken torso sway (side-to-side roll + forward/backward pitch + hiccup dip)
    float rollSway  = 18.0f * sinf(t * 1.9f);
    float pitchSway = 10.0f * cosf(t * 1.2f);
    float hiccupWave = sinf(t * 2.2f);
    float hiccupDip  = (hiccupWave > 0.85f) ? ((hiccupWave - 0.85f) * 140.0f) : 0.0f; // Sudden ~21° front dip

    float crouch[4] = {
      constrain(14.0f - rollSway + pitchSway + hiccupDip, 0.0f, 38.0f), // R3 (Front-Right)
      constrain(14.0f + rollSway + pitchSway + hiccupDip, 0.0f, 38.0f), // L3 (Front-Left)
      constrain(14.0f - rollSway - pitchSway,             0.0f, 34.0f), // R4 (Rear-Right)
      constrain(14.0f + rollSway - pitchSway,             0.0f, 34.0f)  // L4 (Rear-Left)
    };

    // 3. Lurching step cadence: alternates between hurried stumble (2.6Hz) and tipsy pause (0.85Hz)
    float freqHz = 1.75f + 0.90f * sinf(t * 2.1f);

    for (int leg = 0; leg < 4; leg++) {
      // Slight phase wobble on front legs for uneven stumbling timing
      float wobblePhi = (leg < 2) ? (0.22f * sinf(t * 3.3f)) : 0.0f;
      float legPhase = phase + phi[leg] + wobblePhi;

      int hipAngle = (int)roundf(hipBase[leg] + dir[leg] * hipFwdSign[leg] * 33.0f * sinf(legPhase));
      float c = cosf(legPhase);
      float lift = (c > 0.0f) ? (50.0f * c) : 0.0f;
      int footAngle = (int)roundf(footGround[leg] + footLiftSign[leg] * (crouch[leg] + lift));

      setServoAngleSync(hipCh[leg], hipAngle);
      setServoAngleSync(footCh[leg], footAngle);
    }

    if (!pressingCheck("drunk", CPG_DT_MS)) return;
    t += (CPG_DT_MS / 1000.0f);
    phase += 2.0f * (float)M_PI * freqHz * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "drunk") currentCommand = "";
}

// ============================================================================
// --- 50Hz ENDURANCE STRESS-TEST & CRASH BLACK-BOX RECORDER ("stress_test") ---
// ============================================================================
// Runs the 50Hz Sinusoidal CPG Smooth Gait NONSTOP until the user clicks Stop
// OR until the ESP32 resets.
//
// How it survives ANY reset (Brownout, GND Glitch, Watchdog, or Power Cut):
//   1. Layer 1 (__NOINIT_ATTR SRAM): Updated on EVERY single 20ms step (50Hz) with
//      zero Flash wear! Survives Brownout, Watchdog, Panic, and RST pin resets with
//      exact 1-step precision!
//   2. Layer 2 (NVS Flash Preferences): Checkpointed once every 50 steps (1.0 sec)
//      so even if the battery wire completely disconnects for hours, the next boot
//      still shows the exact step/cycle count when power was lost!
#ifndef SESAME_SIMULATION
#include <Preferences.h>
#include <esp_system.h>
__NOINIT_ATTR uint32_t stressMagic;
__NOINIT_ATTR uint32_t stressNoinitSteps;
__NOINIT_ATTR uint32_t stressNoinitSec;
__NOINIT_ATTR uint8_t  stressWasRunning;
#else
uint32_t stressMagic = 0;
uint32_t stressNoinitSteps = 0;
uint32_t stressNoinitSec = 0;
uint8_t  stressWasRunning = 0;
#endif

uint32_t stressLiveSteps      = 0;
uint32_t stressLiveCycles     = 0;
uint32_t stressLiveSec        = 0;
uint32_t stressLastBootSteps  = 0;
uint32_t stressLastBootCycles = 0;
uint32_t stressLastBootSec    = 0;
uint32_t stressBestSteps      = 0;
uint32_t stressCrashCount     = 0;
uint32_t stressFrameComputeUs = 0;
String   stressResetReason    = "Power-On / Normal Boot";

inline void initStressTestRecorder() {
#ifndef SESAME_SIMULATION
  esp_reset_reason_t reason = esp_reset_reason();
  switch (reason) {
    case ESP_RST_BROWNOUT: stressResetReason = "⚡ Brownout Reset (Supply Voltage Dip!)"; break;
    case ESP_RST_POWERON:  stressResetReason = "🔌 Power-On / Hard Power Cut"; break;
    case ESP_RST_EXT:      stressResetReason = "📌 External RST Pin Triggered"; break;
    case ESP_RST_PANIC:    stressResetReason = "💥 CPU Exception / Panic"; break;
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      stressResetReason = "⏱️ Watchdog Timer Reset"; break;
    case ESP_RST_SW:       stressResetReason = "🔄 Software Reboot (OTA / Restart)"; break;
    default:               stressResetReason = "ℹ️ Reset Code #" + String((int)reason); break;
  }

  Preferences prefs;
  prefs.begin("sesame_test", false);
  uint32_t flashPendSteps = prefs.getUInt("pendSteps", 0);
  uint32_t flashPendSec   = prefs.getUInt("pendSec", 0);
  uint32_t savedBest      = prefs.getUInt("bestSteps", 0);
  uint32_t savedCrashes   = prefs.getUInt("crashes", 0);

  uint32_t recoveredSteps = flashPendSteps;
  uint32_t recoveredSec   = flashPendSec;
  if (stressMagic == 0x53455341UL && stressNoinitSteps > recoveredSteps) {
    recoveredSteps = stressNoinitSteps;
    recoveredSec   = stressNoinitSec;
  }

  if (recoveredSteps > 0) {
    prefs.putUInt("lastSteps", recoveredSteps);
    prefs.putUInt("lastSec", recoveredSec);
    if ((stressMagic == 0x53455341UL && stressWasRunning == 1) || flashPendSteps > 0) {
      savedCrashes++;
      prefs.putUInt("crashes", savedCrashes);
    }
    if (recoveredSteps > savedBest) {
      savedBest = recoveredSteps;
      prefs.putUInt("bestSteps", savedBest);
    }
    prefs.putUInt("pendSteps", 0);
    prefs.putUInt("pendSec", 0);
  }

  stressLastBootSteps  = prefs.getUInt("lastSteps", 0);
  stressLastBootCycles = stressLastBootSteps / 25;
  stressLastBootSec    = prefs.getUInt("lastSec", 0);
  stressBestSteps      = savedBest;
  stressCrashCount     = savedCrashes;
  prefs.end();

  stressMagic       = 0x53455341UL;
  stressNoinitSteps = 0;
  stressNoinitSec   = 0;
  stressWasRunning  = 0;

  Serial.printf("[StressTest] Last Run Before Reset: %u steps (%u cycles, %u sec) | Best: %u | Reason: %s\n",
                stressLastBootSteps, stressLastBootCycles, stressLastBootSec, stressBestSteps, stressResetReason.c_str());
#endif
}

inline void clearStressTestHistory() {
  stressLiveSteps      = 0;
  stressLiveCycles     = 0;
  stressLiveSec        = 0;
  stressLastBootSteps  = 0;
  stressLastBootCycles = 0;
  stressLastBootSec    = 0;
  stressBestSteps      = 0;
  stressCrashCount     = 0;
  stressNoinitSteps    = 0;
  stressNoinitSec      = 0;
  stressWasRunning     = 0;
#ifndef SESAME_SIMULATION
  Preferences prefs;
  prefs.begin("sesame_test", false);
  prefs.clear();
  prefs.end();
#endif
  Serial.println("[StressTest] Cleared saved crash/step counters to 0.");
}

inline void runSmoothStressTestGait() {
  Serial.println(F("[StressTest] Starting Infinite 50Hz Smooth CPG Gait (Runs until Stop or Reset)!"));
  setFaceWithMode("walk", FACE_ANIM_LOOP);

  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float dir[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  float phase = 0.0f;
  const float freqHz = 2.0f; // 25 steps per gait cycle at 50Hz (20ms per step)

  stressLiveSteps   = 0;
  stressLiveCycles  = 0;
  stressLiveSec     = 0;
  stressNoinitSteps = 0;
  stressNoinitSec   = 0;
  stressWasRunning  = 1;
  unsigned long startMs = millis();

  while (currentCommand == "stress_test") {
    unsigned long frameStartUs = micros();

    // Execute 1 smooth 50Hz CPG step across all servos
    applyCpgFrame(phase, phi, dir, 34.0f, 48.0f, 0.0f);

    // Measure exact CPU + I2C execution time for this frame (in microseconds)
    stressFrameComputeUs = (uint32_t)(micros() - frameStartUs);

    // Increment crash-surviving step counter immediately in __NOINIT_ATTR RAM (0us Flash overhead!)
    stressLiveSteps++;
    stressLiveCycles  = stressLiveSteps / 25U;
    stressLiveSec     = (uint32_t)((millis() - startMs) / 1000UL);
    stressNoinitSteps = stressLiveSteps;
    stressNoinitSec   = stressLiveSec;
    if (stressLiveSteps > stressBestSteps) {
      stressBestSteps = stressLiveSteps;
    }

#ifndef SESAME_SIMULATION
    // Checkpoint to NVS Flash once every 500 steps (10 seconds) in case battery wire is completely pulled
    if ((stressLiveSteps % 500U) == 0U) {
      Preferences prefs;
      prefs.begin("sesame_test", false);
      prefs.putUInt("pendSteps", stressLiveSteps);
      prefs.putUInt("pendSec", stressLiveSec);
      prefs.putUInt("bestSteps", stressBestSteps);
      prefs.end();
    }
#endif

    if (!pressingCheck("stress_test", CPG_DT_MS)) break;
    phase += 2.0f * (float)M_PI * freqHz * (CPG_DT_MS / 1000.0f);
  }

  // User stopped the test cleanly (not a crash!) -> save final count & clear running flag
  stressWasRunning     = 0;
  stressLastBootSteps  = stressLiveSteps;
  stressLastBootCycles = stressLiveCycles;
  stressLastBootSec    = stressLiveSec;
#ifndef SESAME_SIMULATION
  Preferences prefs;
  prefs.begin("sesame_test", false);
  prefs.putUInt("lastSteps", stressLiveSteps);
  prefs.putUInt("lastSec", stressLiveSec);
  prefs.putUInt("bestSteps", stressBestSteps);
  prefs.putUInt("pendSteps", 0);
  prefs.putUInt("pendSec", 0);
  prefs.end();
#endif
  runStandPose(1);
}


// ============================================================================
// --- NEW GROOVES: FUN & CREATIVE 50Hz GAITS ---
// ============================================================================
// Shared conventions (same as applyCpgFrame):
//   leg order        {FR, FL, RR, RL}   hips {R1, L1, R2, L2}   feet {R3, L3, R4, L4}
//   hip  = center + fwdSign * dir * amp * sin(phase)   -> positive swing = leg forward
//   foot = ground + liftSign * (crouch + lift)         -> bigger = foot higher / body lower
// Hip swing must stay <= 40 deg (hat-safe clamps), crouch + lift <= ~80 deg.

static const float GV_PHI_TROT[4]   = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
static const float GV_PHI_ALL[4]    = {0.0f, 0.0f, 0.0f, 0.0f};
static const float GV_DIR_FWD[4]    = {+1.0f, +1.0f, +1.0f, +1.0f};
static const float GV_DIR_NONE[4]   = {0.0f, 0.0f, 0.0f, 0.0f};
static const float GV_DIR_SPIN_L[4] = {+1.0f, -1.0f, +1.0f, -1.0f};
static const float GV_DIR_SPIN_R[4] = {-1.0f, +1.0f, -1.0f, +1.0f};
static const float GV_HIP_CENTER[4] = {135.0f, 45.0f, 45.0f, 135.0f};
static const float GV_HIP_FWD[4]    = { +1.0f, -1.0f, +1.0f,  -1.0f};
static const float GV_FOOT_GND[4]   = {180.0f,  0.0f,  0.0f, 180.0f};
static const float GV_FOOT_LIFT[4]  = { -1.0f, +1.0f, +1.0f,  -1.0f};
static const uint8_t GV_HIP_CH[4]   = {R1, L1, R2, L2};
static const uint8_t GV_FOOT_CH[4]  = {R3, L3, R4, L4};

// One frame with a separate crouch per leg (applyCpgFrame only has one crouch for all)
inline void applyCpgFramePerLeg(float basePhase, const float phi[4], const float dir[4],
                                float hipAmp, const float lift[4], const float crouch[4],
                                float liftSharpness = 1.0f) {
  for (int leg = 0; leg < 4; leg++) {
    float legPhase = basePhase + phi[leg];
    int hipAngle = (int)roundf(GV_HIP_CENTER[leg] + GV_HIP_FWD[leg] * dir[leg] * hipAmp * sinf(legPhase));
    float c = cosf(legPhase);
    float l = (c > 0.0f) ? lift[leg] * powf(c, liftSharpness) : 0.0f;
    int footAngle = (int)roundf(GV_FOOT_GND[leg] + GV_FOOT_LIFT[leg] * constrain(crouch[leg] + l, 0.0f, 85.0f));
    setServoAngleSync(GV_HIP_CH[leg], hipAngle);
    setServoAngleSync(GV_FOOT_CH[leg], footAngle);
  }
}

// Run plain CPG frames for `ms` milliseconds. Returns false if the command was interrupted.
inline bool cpgSection(const char* cmd, float &phase, const float phi[4], const float dir[4],
                       float hipAmp, float liftAmp, float crouch, float freqHz, int ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < (unsigned long)ms) {
    applyCpgFrame(phase, phi, dir, hipAmp, liftAmp, crouch);
    if (!pressingCheck(cmd, CPG_DT_MS)) return false;
    phase += 2.0f * (float)M_PI * freqHz * (CPG_DT_MS / 1000.0f);
  }
  return true;
}

// ---------------------------------------------------------------------------
// 1. COCONUT PARTY ("party") - the fun gait for "Hey Coconut!"
//    bounce -> spin left -> hip shimmy -> spin right -> butt wiggle -> bow
// ---------------------------------------------------------------------------
inline void runPartyGait() {
  Serial.println(F("COCONUT PARTY (fun medley)"));
  float phase = 0.0f;

  for (int round = 0; round < 2; round++) {
    // a) Bouncy pronk: all four feet pulse together so the body bobs up and down
    setFaceWithMode("excited", FACE_ANIM_LOOP);
    if (!cpgSection("party", phase, GV_PHI_ALL, GV_DIR_NONE, 0.0f, 55.0f, 0.0f, 2.4f, 1600)) return;

    // b) Spin left
    setFaceWithMode("happy", FACE_ANIM_LOOP);
    if (!cpgSection("party", phase, GV_PHI_TROT, GV_DIR_SPIN_L, 36.0f, 48.0f, 0.0f, 2.2f, 1300)) return;

    // c) Hip shimmy: feet planted, hips twist the body left-right quickly
    setFaceWithMode("love", FACE_ANIM_LOOP);
    {
      unsigned long t0 = millis();
      while (millis() - t0 < 1300) {
        for (int leg = 0; leg < 4; leg++) {
          int hip = (int)roundf(GV_HIP_CENTER[leg] + GV_HIP_FWD[leg] * GV_DIR_SPIN_L[leg] * 20.0f * sinf(phase));
          setServoAngleSync(GV_HIP_CH[leg], hip);
          setServoAngleSync(GV_FOOT_CH[leg], (int)GV_FOOT_GND[leg]);
        }
        if (!pressingCheck("party", CPG_DT_MS)) return;
        phase += 2.0f * (float)M_PI * 3.0f * (CPG_DT_MS / 1000.0f);
      }
    }

    // d) Spin right
    setFaceWithMode("happy", FACE_ANIM_LOOP);
    if (!cpgSection("party", phase, GV_PHI_TROT, GV_DIR_SPIN_R, 36.0f, 48.0f, 0.0f, 2.2f, 1300)) return;

    // e) Butt wiggle: rear sways left/right while the front stays low
    setFaceWithMode("cute", FACE_ANIM_LOOP);
    {
      unsigned long t0 = millis();
      while (millis() - t0 < 1400) {
        float sway = 20.0f * sinf(phase);
        const float crouch[4] = {12.0f, 12.0f, constrain(18.0f - sway, 0.0f, 40.0f), constrain(18.0f + sway, 0.0f, 40.0f)};
        const float lift[4] = {0, 0, 0, 0};
        applyCpgFramePerLeg(phase, GV_PHI_ALL, GV_DIR_NONE, 0.0f, lift, crouch);
        if (!pressingCheck("party", CPG_DT_MS)) return;
        phase += 2.0f * (float)M_PI * 2.6f * (CPG_DT_MS / 1000.0f);
      }
    }
  }

  // f) Final bow: front down, rear up
  setFaceWithMode("happy", FACE_ANIM_LOOP);
  {
    const int bow[8] = {135, 45, 45, 135, 0, 180 - 50, 0 + 50, 180};
    smoothMoveServosTo(bow, 500);
    if (!pressingCheck("party", 700)) return;
  }
  runStandPose(1);
  setFaceWithMode("happy", FACE_ANIM_LOOP);
  if (currentCommand == "party") currentCommand = "";
}

// ---------------------------------------------------------------------------
// 2. ARMY CRAWL ("army_crawl") - body low to the floor, short careful steps
//    Servo note: a low body puts more load on the foot servos, so the crouch
//    is limited to 32 deg and the gait stops after walkCycles like the others.
// ---------------------------------------------------------------------------
inline void runArmyCrawlGait() {
  Serial.println(F("ARMY CRAWL (low belly crawl)"));
  setFaceWithMode("angry", FACE_ANIM_LOOP);
  float phase = 0.0f;
  // Ease down first so the servos don't snap into the crouch
  const int low[8] = {135, 45, 45, 135, 32, 180 - 32, 32, 180 - 32};
  smoothMoveServosTo(low, 500);
  if (!cpgSection("army_crawl", phase, GV_PHI_TROT, GV_DIR_FWD, 30.0f, 20.0f, 32.0f, 1.2f, walkCycles * 800)) return;
  runStandPose(1);
  if (currentCommand == "army_crawl") currentCommand = "";
}

// ---------------------------------------------------------------------------
// 3. RIPPLE ("ripple") - one leg at a time, FR -> RR -> FL -> RL, like a wave
//    Sharper lift pulse (cos^3) so only one foot is really in the air.
// ---------------------------------------------------------------------------
inline void runRippleGait() {
  Serial.println(F("RIPPLE WAVE WALK"));
  setFaceWithMode("walk", FACE_ANIM_LOOP);
  const float phi[4] = {0.0f, (float)M_PI, 0.5f * (float)M_PI, 1.5f * (float)M_PI};
  const float lift[4] = {52.0f, 52.0f, 52.0f, 52.0f};
  const float crouch[4] = {0, 0, 0, 0};
  float phase = 0.0f;
  int totalFrames = walkCycles * 38;
  for (int f = 0; f < totalFrames; f++) {
    applyCpgFramePerLeg(phase, phi, GV_DIR_FWD, 30.0f, lift, crouch, 3.0f);
    if (!pressingCheck("ripple", CPG_DT_MS)) return;
    phase += 2.0f * (float)M_PI * 1.3f * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "ripple") currentCommand = "";
}

// ---------------------------------------------------------------------------
// 4. TIPTOE ("tiptoe") - tiny, quick, sneaky steps
// ---------------------------------------------------------------------------
inline void runTiptoeGait() {
  Serial.println(F("TIPTOE SNEAK"));
  setFaceWithMode("cute", FACE_ANIM_LOOP);
  float phase = 0.0f;
  if (!cpgSection("tiptoe", phase, GV_PHI_TROT, GV_DIR_FWD, 12.0f, 32.0f, 0.0f, 3.4f, walkCycles * 600)) return;
  runStandPose(1);
  if (currentCommand == "tiptoe") currentCommand = "";
}

// ---------------------------------------------------------------------------
// 5. LIMP ("limp") - comedy injured puppy: rear-left leg barely moves and the
//    body dips whenever that leg should carry weight
// ---------------------------------------------------------------------------
inline void runLimpGait() {
  Serial.println(F("LIMP (injured puppy)"));
  setFaceWithMode("sad", FACE_ANIM_LOOP);
  const float dir[4] = {1.0f, 1.0f, 1.0f, 0.3f};
  const float lift[4] = {46.0f, 46.0f, 46.0f, 8.0f};
  float phase = 0.0f;
  int totalFrames = walkCycles * 32;
  for (int f = 0; f < totalFrames; f++) {
    float badLegStance = -cosf(phase + GV_PHI_TROT[3]);           // > 0 while RL is on the ground
    float dip = (badLegStance > 0.0f) ? 16.0f * badLegStance : 0.0f;
    const float crouch[4] = {0.0f, 0.0f, dip * 0.6f, dip};
    applyCpgFramePerLeg(phase, GV_PHI_TROT, dir, 30.0f, lift, crouch);
    if (!pressingCheck("limp", CPG_DT_MS)) return;
    phase += 2.0f * (float)M_PI * 1.6f * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "limp") currentCommand = "";
}

// ---------------------------------------------------------------------------
// 6. ZOMBIE ("zombie") - slow lurch, nose down, random freezes
// ---------------------------------------------------------------------------
inline void runZombieGait() {
  Serial.println(F("ZOMBIE LURCH"));
  setFaceWithMode("dead", FACE_ANIM_LOOP);
  float phase = 0.0f, t = 0.0f;
  int totalFrames = walkCycles * 50;
  const float lift[4] = {42.0f, 42.0f, 42.0f, 42.0f};
  for (int f = 0; f < totalFrames; f++) {
    float sway = 8.0f * sinf(t * 0.9f);                              // slow side-to-side roll
    float frontLean = 24.0f;                                         // nose down like a zombie
    const float crouch[4] = {constrain(frontLean - sway, 0.0f, 40.0f), constrain(frontLean + sway, 0.0f, 40.0f),
                             constrain(-sway, 0.0f, 20.0f),           constrain(sway, 0.0f, 20.0f)};
    const float phi[4] = {0.0f, (float)M_PI + 0.35f * sinf(t * 0.7f), (float)M_PI, 0.0f}; // uneven timing
    applyCpgFramePerLeg(phase, phi, GV_DIR_FWD, 34.0f, lift, crouch);
    if (!pressingCheck("zombie", CPG_DT_MS)) return;
    t += CPG_DT_MS / 1000.0f;
    bool freeze = sinf(t * 1.7f) > 0.90f;                            // short stalls = lurching
    if (!freeze) phase += 2.0f * (float)M_PI * 0.8f * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "zombie") currentCommand = "";
}

// ---------------------------------------------------------------------------
// 7. SALSA ("salsa") - in place: body rolls left/right on the beat while the
//    hips twist, with a stronger accent every third beat
// ---------------------------------------------------------------------------
inline void runSalsaGait() {
  Serial.println(F("SALSA (in-place dance)"));
  setFaceWithMode("love", FACE_ANIM_LOOP);
  float phase = 0.0f, t = 0.0f;
  int totalFrames = walkCycles * 30;
  const float beatHz = 1.9f;
  for (int f = 0; f < totalFrames; f++) {
    float accent = 1.0f + 0.45f * sinf(2.0f * (float)M_PI * beatHz / 3.0f * t); // every 3rd beat is bigger
    float roll = 20.0f * accent * sinf(phase);                                    // right side down / left side down
    const float crouch[4] = {constrain(10.0f + roll, 0.0f, 40.0f), constrain(10.0f - roll, 0.0f, 40.0f),
                             constrain(10.0f + roll, 0.0f, 40.0f), constrain(10.0f - roll, 0.0f, 40.0f)};
    const float lift[4] = {0, 0, 0, 0};
    for (int leg = 0; leg < 4; leg++) {
      int hip = (int)roundf(GV_HIP_CENTER[leg] + GV_HIP_FWD[leg] * GV_DIR_SPIN_L[leg] * 14.0f * sinf(phase + 0.5f * (float)M_PI));
      int foot = (int)roundf(GV_FOOT_GND[leg] + GV_FOOT_LIFT[leg] * crouch[leg]);
      setServoAngleSync(GV_HIP_CH[leg], hip);
      setServoAngleSync(GV_FOOT_CH[leg], foot);
    }
    (void)lift;
    if (!pressingCheck("salsa", CPG_DT_MS)) return;
    t += CPG_DT_MS / 1000.0f;
    phase += 2.0f * (float)M_PI * beatHz * (CPG_DT_MS / 1000.0f);
  }
  runStandPose(1);
  if (currentCommand == "salsa") currentCommand = "";
}

// ---------------------------------------------------------------------------
// 8. SPRINKLER ("sprinkler") - six clicky turn steps to the right with pauses,
//    then one smooth spin back to the left. Twice.
// ---------------------------------------------------------------------------
inline void runSprinklerDance() {
  Serial.println(F("SPRINKLER DANCE"));
  setFaceWithMode("excited", FACE_ANIM_LOOP);
  float phase = 0.0f;
  for (int rep = 0; rep < 2; rep++) {
    for (int click = 0; click < 6; click++) {
      if (!cpgSection("sprinkler", phase, GV_PHI_TROT, GV_DIR_SPIN_R, 36.0f, 48.0f, 0.0f, 2.2f, 240)) return;
      // pause = hold a plain stand frame
      if (!cpgSection("sprinkler", phase, GV_PHI_TROT, GV_DIR_NONE, 0.0f, 0.0f, 0.0f, 0.0f, 200)) return;
    }
    setFaceWithMode("happy", FACE_ANIM_LOOP);
    if (!cpgSection("sprinkler", phase, GV_PHI_TROT, GV_DIR_SPIN_L, 36.0f, 48.0f, 0.0f, 2.4f, 1500)) return;
    if (!cpgSection("sprinkler", phase, GV_PHI_TROT, GV_DIR_NONE, 0.0f, 0.0f, 0.0f, 0.0f, 300)) return;
    setFaceWithMode("excited", FACE_ANIM_LOOP);
  }
  runStandPose(1);
  if (currentCommand == "sprinkler") currentCommand = "";
}

#endif // SESAME_DYNAMIC_GAITS_H

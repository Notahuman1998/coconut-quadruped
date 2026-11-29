#ifndef SESAME_STATIC_POSES_H
#define SESAME_STATIC_POSES_H

#include "movement-common.h"

// ============================================================================
// --- IN-PLACE STATIC & EXPRESSIVE POSES (NO FLOOR TRANSLATION) ---
// ============================================================================
// These poses keep Sesame in its current spot on the desk while emoting,
// stretching, or jumping vertically, then return cleanly to Stand or Rest.

inline void runRestPose() {
  Serial.println(F("REST (GENTLE LOWER + AUTO RELAX)"));
  setFaceWithMode("rest", FACE_ANIM_BOOMERANG);
  const int restTargets[8] = {90, 90, 90, 90, 90, 90, 90, 90};
  smoothMoveServosTo(restTargets, 800);
  delayWithFace(120);
  relaxServos(); // Cut PWM immediately after belly touches down -> 0mA load on servos!
}

// Compact Backpack / Case Fold ("pack"):
// 1. Aligns all 4 Hips (R1, R2, L1, L2) to 90° (perpendicular to the body sides).
// 2. Folds all 4 Lower Legs/Feet (R4=180°, R3=0°, L3=180°, L4=0°) straight UPWARD
//    alongside the body for minimum footprint.
// 3. Automatically calls relaxServos() (0mA PWM off) after folding so external pressure
//    inside a backpack or case never stalls or strips the servo gears!
inline void runPackPose() {
  Serial.println(F("PACK / SLEEP FOLD (HIPS 90 SIDE + LEGS UP + AUTO RELAX)"));
  setFaceWithMode("sleepy", FACE_ANIM_BOOMERANG);
  // Step 1: Lower belly gently to horizontal & set hips to 90° perpendicular
  const int midTargets[8] = {90, 90, 90, 90, 90, 90, 90, 90};
  smoothMoveServosTo(midTargets, 450);
  // Step 2: Fold all 4 lower legs straight upward (R4=180, R3=0, L3=180, L4=0)
  const int packTargets[8] = {90, 90, 90, 90, 180, 0, 180, 0};
  smoothMoveServosTo(packTargets, 650);
  delayWithFace(250);
  relaxServos(); // Cut PWM so backpack pressure cannot stall motors!
}

inline void runStandPose(int face) {
  Serial.println(F("STAND"));
  if (face == 1) setFaceWithMode("stand", FACE_ANIM_ONCE);
  // Glide instead of slamming: every move ends here, and the old instant jump drove the
  // feet into the floor at full speed under the robot's weight (tools/servo_stress).
  // Already standing -> smoothMoveServosTo returns at once, so this costs nothing then.
  smoothMoveServosTo(STAND_POSE, glideMsFor(STAND_POSE));     // STAND_POSE: config.h section 4
  if (face == 1) enterIdle();
}

// Original Sesame wave, with 2 servo-saving changes that keep the same look:
//   1. The foot tops out at WAVE_TOP (165) instead of 180. 180 is the very end of the pulse
//      range, right next to the servo's internal hard stop, and the foot hit it at full speed
//      on every swing.
//   2. Getting INTO the pose (foot up 0 -> 165, rear foot 0 -> 80) is a quick 300 ms glide
//      instead of one jump. That was the biggest single slam (165-180 deg at full speed, while
//      the rear foot drops the body). The swings themselves stay instant: they are in the air.
// (The way back to stand already glides: runStandPose.)
// Settings WAVE_TOP / WAVE_BOTTOM / WAVE_ENTER_MS: config.h section 6.

inline void runWavePose() {
  Serial.println(F("WAVE"));
  setFaceWithMode("wave", FACE_ANIM_ONCE);
  runStandPose(0);
  delayWithFace(200);
  const int pose[8] = {100, 45, 45, 90, 80, 180, WAVE_TOP, 180};   // R1 R2 L1 L2 R4 R3 L3 L4
  smoothMoveServosTo(pose, WAVE_ENTER_MS);
  delayWithFace(500);
  for (int i = 0; i < 4; i++) {
    setServoAngle(L3, WAVE_TOP); delayWithFace(300);
    setServoAngle(L3, WAVE_BOTTOM); delayWithFace(300);
  }
  runStandPose(1);
  if (currentCommand == "wave") currentCommand = "";
}

// Wave ONE front leg ("wave_left" / "wave_right"). Same motion as runWavePose(), mirrored for the right.
inline void runWaveSide(bool left) {
  const char* cmd = left ? "wave_left" : "wave_right";
  Serial.println(left ? F("WAVE LEFT LEG") : F("WAVE RIGHT LEG"));
  setFaceWithMode("wave", FACE_ANIM_ONCE);
  runStandPose(0);
  delayWithFace(150);
  // Mirror rule between the sides: angle_right = 180 - angle_left
  auto m = [left](int a) { return left ? a : 180 - a; };
  const uint8_t supportFoot = left ? R4 : L4;   // rear foot on the other side lifts a bit to tip the body back
  const uint8_t waveFoot    = left ? L3 : R3;   // the front foot that waves
  const uint8_t rearHip     = left ? L2 : R2;
  const uint8_t otherFront  = left ? R1 : L1;
  int pose[8];
  for (int i = 0; i < 8; i++) pose[i] = currentServoAngles[i];
  pose[supportFoot] = m(80); pose[waveFoot] = m(WAVE_TOP);
  pose[rearHip] = m(90);     pose[otherFront] = m(100);
  smoothMoveServosTo(pose, WAVE_ENTER_MS);
  delayWithFace(200);
  for (int i = 0; i < 3; i++) {
    setServoAngle(waveFoot, m(WAVE_TOP)); delayWithFace(250);
    setServoAngle(waveFoot, m(WAVE_BOTTOM)); delayWithFace(250);
  }
  runStandPose(1);
  if (currentCommand == cmd) currentCommand = "";
}

inline void runDancePose() {
  Serial.println(F("DANCE"));
  setFaceWithMode("dance", FACE_ANIM_LOOP);
  // Same moves and beat as before (300 ms per step), but each step glides instead of slamming.
  const int start[8] = {90, 90, 90, 90, 160, 160, 10, 10};
  const int stepA[8] = {90, 90, 90, 90, 115, 115, 10, 10};
  const int stepB[8] = {90, 90, 90, 90, 160, 160, 65, 65};
  smoothMoveServosTo(start, glideMsFor(start));
  delayWithFace(100);
  for (int i = 0; i < 5; i++) {
    smoothMoveServosTo(stepA, 240); delayWithFace(60);
    smoothMoveServosTo(stepB, 240); delayWithFace(60);
  }
  runStandPose(1);
  if (currentCommand == "dance") currentCommand = "";
}

inline void runPointPose() {
  Serial.println(F("POINT"));
  setFaceWithMode("point", FACE_ANIM_BOOMERANG);
  const int pointPose[8] = {135, 100, 25, 90, 80, 170, 145, 180};   // R1 R2 L1 L2 R4 R3 L3 L4
  smoothMoveServosTo(pointPose, 450);
  delayWithFace(1550);
  runStandPose(1);
  if (currentCommand == "point") currentCommand = "";
}

inline void runPushupPose() {
  Serial.println(F("PUSHUP"));
  setFaceWithMode("pushup", FACE_ANIM_ONCE);
  runStandPose(0);
  delayWithFace(200);
  setServoAngle(L1, 0);
  setServoAngle(R1, 180);
  setServoAngle(L3, 90);
  setServoAngle(R3, 90);
  delayWithFace(500);
  for (int i = 0; i < 4; i++) {
    setServoAngle(L3, 0);
    setServoAngle(R3, 180);
    delayWithFace(600);
    setServoAngle(L3, 90);
    setServoAngle(R3, 90);
    delayWithFace(500);
  }
  runStandPose(1);
  if (currentCommand == "pushup") currentCommand = "";
}

inline void runBowPose() {
  Serial.println(F("BOW"));
  setFaceWithMode("bow", FACE_ANIM_ONCE);
  runStandPose(0);
  delayWithFace(200);
  setServoAngle(L1, 0);
  setServoAngle(R1, 180);
  setServoAngle(L3, 0);
  setServoAngle(R3, 180);
  setServoAngle(L2, 180);
  setServoAngle(R2, 0);
  setServoAngle(R4, 0);
  setServoAngle(L4, 180);
  delayWithFace(600);
  setServoAngle(L3, 90);
  setServoAngle(R3, 90);
  delayWithFace(3000);
  runStandPose(1);
  if (currentCommand == "bow") currentCommand = "";
}

inline void runCutePose() {
  Serial.println(F("CUTE"));
  setFaceWithMode("cute", FACE_ANIM_ONCE);
  runStandPose(0);
  delayWithFace(200);
  setServoAngle(L2, 160);
  setServoAngle(R2, 20);
  setServoAngle(R4, 180);
  setServoAngle(L4, 0);
  setServoAngle(L1, 0);
  setServoAngle(R1, 180);
  setServoAngle(L3, 180);
  setServoAngle(R3, 0);
  delayWithFace(200);
  for (int i = 0; i < 5; i++) {
    setServoAngle(R4, 180);
    setServoAngle(L4, 45);
    delayWithFace(300);
    setServoAngle(R4, 135);
    setServoAngle(L4, 0);
    delayWithFace(300);
  }
  runStandPose(1);
  if (currentCommand == "cute") currentCommand = "";
}

inline void runFreakyPose() {
  Serial.println(F("FREAKY"));
  setFaceWithMode("freaky", FACE_ANIM_ONCE);
  runStandPose(0);
  delayWithFace(200);
  setServoAngle(L1, 0);
  setServoAngle(R1, 180);
  setServoAngle(L2, 180);
  setServoAngle(R2, 0);
  setServoAngle(R4, 90);
  setServoAngle(R3, 0);
  delayWithFace(200);
  for (int i = 0; i < 3; i++) {
    setServoAngle(R3, 25);
    delayWithFace(400);
    setServoAngle(R3, 0);
    delayWithFace(400);
  }
  runStandPose(1);
  if (currentCommand == "freaky") currentCommand = "";
}

inline void runShakePose() {
  Serial.println(F("SHAKE"));
  setFaceWithMode("shake", FACE_ANIM_ONCE);
  runStandPose(0);
  delayWithFace(200);
  setServoAngle(R1, 135); setServoAngle(L1, 45); setServoAngle(L3, 90); setServoAngle(R3, 90);
  setServoAngle(L2, 90); setServoAngle(R2, 90);
  delayWithFace(200);
  for (int i = 0; i < 5; i++) {   // rear feet shake 0..45 deg: glide (was a slam into the floor each time)
    int t[8];
    for (int k = 0; k < 8; k++) t[k] = currentServoAngles[k];
    t[R4] = 45; t[L4] = 135; smoothMoveServosTo(t, 220); delayWithFace(80);
    t[R4] = 0;  t[L4] = 180; smoothMoveServosTo(t, 220); delayWithFace(80);
  }
  runStandPose(1);
  if (currentCommand == "shake") currentCommand = "";
}

inline void runShrugPose() {
  Serial.println(F("SHRUG"));
  runStandPose(0);
  setFaceWithMode("dead", FACE_ANIM_ONCE);
  delayWithFace(200);
  smoothFoldFeetTo90(700);
  delayWithFace(1000);
  setFaceWithMode("shrug", FACE_ANIM_ONCE);
  setServoAngle(R3, 0); setServoAngle(R4, 180); setServoAngle(L3, 180); setServoAngle(L4, 0);
  delayWithFace(1500);
  runStandPose(1);
  if (currentCommand == "shrug") currentCommand = "";
}

inline void runDeadPose() {
  Serial.println(F("DEAD"));
  runStandPose(0);
  setFaceWithMode("dead", FACE_ANIM_BOOMERANG);
  delayWithFace(200);
  smoothFoldFeetTo90(750);
  delayWithFace(120);
  relaxServos(); // Cut PWM immediately after belly touches down!
  if (currentCommand == "dead") currentCommand = "";
}

// 3-Axis Body Roll / Pitch / Yaw (In-place horizon gimbal posture showcase)
inline void runBalancePose() {
  Serial.println(F("BALANCE"));
  setFaceWithMode("surprised", FACE_ANIM_LOOP);
  runStandPose(0);
  delayWithFace(150);

  for (int i = 0; i < 2; i++) {
    setServoAngle(R3, 110); setServoAngle(L3, 70);
    setServoAngle(R4, 0);   setServoAngle(L4, 180);
    delayWithFace(320);

    setServoAngle(R3, 110); setServoAngle(R4, 70);
    setServoAngle(L3, 0);   setServoAngle(L4, 180);
    delayWithFace(320);

    setServoAngle(R3, 180); setServoAngle(L3, 0);
    setServoAngle(R4, 70);  setServoAngle(L4, 110);
    delayWithFace(320);

    setServoAngle(L3, 70);  setServoAngle(L4, 110);
    setServoAngle(R3, 180); setServoAngle(R4, 0);
    delayWithFace(320);
  }

  setServoAngle(R3, 180); setServoAngle(L3, 0);
  setServoAngle(R4, 0);   setServoAngle(L4, 180);
  setServoAngle(R1, 165); setServoAngle(L1, 75);
  setServoAngle(R2, 75);  setServoAngle(L2, 165);
  delayWithFace(350);
  setServoAngle(R1, 105); setServoAngle(L1, 15);
  setServoAngle(R2, 15);  setServoAngle(L2, 105);
  delayWithFace(350);

  runStandPose(1);
  if (currentCommand == "balance") currentCommand = "";
}

// Puppy Wiggle (Play-bow front down + rapid rear tail/hip wag in place)
inline void runWigglePose() {
  Serial.println(F("WIGGLE"));
  setFaceWithMode("cute", FACE_ANIM_LOOP);
  runStandPose(0);
  delayWithFace(150);

  setServoAngle(R3, 110); setServoAngle(L3, 70);
  setServoAngle(R4, 0);   setServoAngle(L4, 180);
  delayWithFace(200);

  for (int i = 0; i < 6; i++) {
    setServoAngle(R2, 85);  setServoAngle(L2, 175);
    setServoAngle(R4, 30);  setServoAngle(L4, 180);
    delayWithFace(150);

    setServoAngle(R2, 5);   setServoAngle(L2, 95);
    setServoAngle(R4, 0);   setServoAngle(L4, 150);
    delayWithFace(150);
  }
  runStandPose(1);
  if (currentCommand == "wiggle") currentCommand = "";
}

// Funky Twist (Rhythmic yaw torso twist & shoulder roll in place)
inline void runTwistPose() {
  Serial.println(F("TWIST"));
  setFaceWithMode("dance", FACE_ANIM_LOOP);
  runStandPose(0);
  delayWithFace(150);

  for (int i = 0; i < 5; i++) {
    setServoAngle(R1, 170); setServoAngle(L1, 80);
    setServoAngle(R2, 80);  setServoAngle(L2, 170);
    setServoAngle(R3, 145); setServoAngle(L3, 0);
    delayWithFace(240);

    setServoAngle(R1, 100); setServoAngle(L1, 10);
    setServoAngle(R2, 10);  setServoAngle(L2, 100);
    setServoAngle(R3, 180); setServoAngle(L3, 35);
    delayWithFace(240);
  }
  runStandPose(1);
  if (currentCommand == "twist") currentCommand = "";
}

// Excited Bounce / Pronk (4-legged synchronous crouch & spring hop in place)
inline void runBouncePose() {
  Serial.println(F("BOUNCE"));
  setFaceWithMode("excited", FACE_ANIM_LOOP);
  runStandPose(0);
  delayWithFace(150);

  for (int i = 0; i < 4; i++) {
    setServoAngle(R3, 110); setServoAngle(L3, 70);
    setServoAngle(R4, 70);  setServoAngle(L4, 110);
    delayWithFace(180);

    setServoAngle(R3, 180); setServoAngle(L3, 0);
    setServoAngle(R4, 0);   setServoAngle(L4, 180);
    delayWithFace(220);
  }
  runStandPose(1);
  if (currentCommand == "bounce") currentCommand = "";
}

// Explosive 4-Phase Vertical Micro-Jump ("jump")
inline void runJumpPose() {
  Serial.println(F("EXPLOSIVE MICRO-JUMP"));
  setFaceWithMode("surprised", FACE_ANIM_LOOP);

  setServoAngleSync(R1, 135);
  setServoAngleSync(R2, 45);
  setServoAngleSync(L1, 45);
  setServoAngleSync(L2, 135);

  for (int rep = 0; rep < 3; rep++) {
    setFaceWithMode("thinking", FACE_ANIM_LOOP);
    for (int step = 0; step <= 15; step++) {
      float t = (float)step / 15.0f;
      int angle180 = (int)(180.0f - 80.0f * t);
      int angle0   = (int)(0.0f   + 80.0f * t);
      setServoAngleSync(R3, angle180);
      setServoAngleSync(L4, angle180);
      setServoAngleSync(L3, angle0);
      setServoAngleSync(R4, angle0);
      if (!pressingCheck("jump", 18)) return;
    }
    if (!pressingCheck("jump", 300)) return;

    setFaceWithMode("excited", FACE_ANIM_LOOP);
    setServoAngleSync(R3, 180);
    setServoAngleSync(L4, 180);
    setServoAngleSync(L3, 0);
    setServoAngleSync(R4, 0);
    if (!pressingCheck("jump", 130)) return;

    setServoAngleSync(R3, 135);
    setServoAngleSync(L4, 135);
    setServoAngleSync(L3, 45);
    setServoAngleSync(R4, 45);
    if (!pressingCheck("jump", 180)) return;

    for (int step = 0; step <= 10; step++) {
      float t = (float)step / 10.0f;
      int angle180 = (int)(135.0f + 45.0f * t);
      int angle0   = (int)(45.0f  - 45.0f * t);
      setServoAngleSync(R3, angle180);
      setServoAngleSync(L4, angle180);
      setServoAngleSync(L3, angle0);
      setServoAngleSync(R4, angle0);
      if (!pressingCheck("jump", 18)) return;
    }
    if (!pressingCheck("jump", 350)) return;
  }

  runStandPose(1);
  if (currentCommand == "jump") currentCommand = "";
}

#endif // SESAME_STATIC_POSES_H

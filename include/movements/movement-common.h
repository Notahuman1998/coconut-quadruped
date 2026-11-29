#ifndef SESAME_MOVEMENT_COMMON_H
#define SESAME_MOVEMENT_COMMON_H

#include <Arduino.h>
#include <math.h>
#include "../config.h"

// ============================================================================
// --- SERVO CHANNEL MAPPING & SHARED MOVEMENT HELPERS ---
// ============================================================================
enum ServoName : uint8_t {
  R1 = 0, // Front-Right Hip
  R2 = 1, // Rear-Right Hip
  L1 = 2, // Front-Left Hip
  L2 = 3, // Rear-Left Hip
  R4 = 4, // Rear-Right Foot  (0° = Down, 90° = Up)
  R3 = 5, // Front-Right Foot (180° = Down, 90° = Up)
  L3 = 6, // Front-Left Foot  (0° = Down, 90° = Up)
  L4 = 7  // Rear-Left Foot   (180° = Down, 90° = Up)
};

const String ServoNames[] = {"R1", "R2", "L1", "L2", "R4", "R3", "L3", "L4"};

inline int servoNameToIndex(const String& servo) {
  if (servo == "L1") return L1;
  if (servo == "L2") return L2;
  if (servo == "L3") return L3;
  if (servo == "L4") return L4;
  if (servo == "R1") return R1;
  if (servo == "R2") return R2;
  if (servo == "R3") return R3;
  if (servo == "R4") return R4;
  return -1;
}

#ifndef FACE_ANIM_MODE_DEFINED
#define FACE_ANIM_MODE_DEFINED
enum FaceAnimMode : uint8_t {
  FACE_ANIM_LOOP = 0,
  FACE_ANIM_ONCE = 1,
  FACE_ANIM_BOOMERANG = 2
};
#endif

// External globals and helpers used by static poses & dynamic gaits
extern int frameDelay;
extern int walkCycles;
extern String currentCommand;

extern void setServoAngle(uint8_t channel, int angle);
extern void setServoAngleSync(uint8_t channel, int angle);
extern void relaxServos();
extern void setFace(const String& faceName);
extern void setFaceMode(FaceAnimMode mode);
extern void setFaceWithMode(const String& faceName, FaceAnimMode mode);
extern void delayWithFace(unsigned long ms);
extern void enterIdle();
extern bool pressingCheck(String cmd, int ms);

// Static Poses Prototypes (defined in static-poses.h)
void runRestPose();
void runPackPose();
void runStandPose(int face = 1);
void runWavePose();
void runWaveSide(bool left);
void runDancePose();
void runPointPose();
void runPushupPose();
void runBowPose();
void runCutePose();
void runFreakyPose();
void runShakePose();
void runShrugPose();
void runDeadPose();
void runBalancePose();
void runWigglePose();
void runTwistPose();
void runBouncePose();
void runJumpPose();

// Dynamic Locomotion Gaits Prototypes (defined in dynamic-gaits.h)
void runSwimPose();
void runWormPose();
void runCrabPose();
void runWalkPose();
void runWalkBackward();
void runTurnLeft();
void runTurnRight();
void runTrotGait();
void runBoundGait();
void runPaceGait();
void runCrawlGait();
void runStrafeLeft();
void runStrafeRight();
void runMoonwalk();
void runProwlGait();
void runCpgTrotGait();
void runCpgReverseGait();
void runLionSprintGait();
void runSpinLeft();
void runSpinRight();
void runVortexSpin();
void runFigure8Gait();
void runShadowBoxerGait();
void runDinoStompGait();
void runDrunkGait();
void runSmoothStressTestGait();
void initStressTestRecorder();
void clearStressTestHistory();

// Fun & creative 50Hz gaits (defined in dynamic-gaits.h, "NEW GROOVES" section)
void runPartyGait();        // "party"      Coconut Party medley (the "hey Coconut" fun gait)
void runArmyCrawlGait();    // "army_crawl" low belly crawl
void runRippleGait();       // "ripple"     one-leg-at-a-time wave walk
void runTiptoeGait();       // "tiptoe"     tiny fast sneaky steps
void runLimpGait();         // "limp"       comedy injured-puppy limp
void runZombieGait();       // "zombie"     slow lurching, stalling walk
void runSalsaGait();        // "salsa"      in-place hip & body dance
void runSprinklerDance();   // "sprinkler"  clicky turn steps + smooth spin back

// ============================================================================
// --- SMOOTH COSINE-EASED INTERPOLATION (PROTECTS BATTERY & SERVO GEARS) ---
// ============================================================================
// Smoothly moves all 8 servos from their current angles to targetAngles[8]
// along a 50Hz cosine ease-in-out curve over durationMs milliseconds.
inline void smoothMoveServosTo(const int targetAngles[8], int durationMs = 750) {
  int startAngles[8];
  int maxDelta = 0;
  for (int i = 0; i < 8; i++) {
    startAngles[i] = currentServoAngles[i];
    int diff = abs(targetAngles[i] - startAngles[i]);
    if (diff > maxDelta) maxDelta = diff;
  }
  if (maxDelta <= 3) {
    for (int i = 0; i < 8; i++) setServoAngleSync(i, targetAngles[i]);
    return;
  }
  const int stepMs = 20;
  int steps = max(1, durationMs / stepMs);
  for (int s = 1; s <= steps; s++) {
    float t = (float)s / (float)steps;
    float ease = 0.5f * (1.0f - cosf((float)M_PI * t));
    for (int i = 0; i < 8; i++) {
      int ang = (int)roundf(startAngles[i] + (targetAngles[i] - startAngles[i]) * ease);
      setServoAngleSync(i, ang);
    }
    delayWithFace(stepMs);
  }
}

// Glide ONE servo to an angle (the other 7 hold still), cosine-eased.
inline void glideServoTo(uint8_t channel, int angle, int durationMs) {
  int targets[8];
  for (int i = 0; i < 8; i++) targets[i] = currentServoAngles[i];
  targets[channel] = angle;
  smoothMoveServosTo(targets, durationMs);
}

// How long a glide should take for the biggest joint change: ~2.5 ms per degree, at least
// 150 ms. (0 -> 180 deg = 600 ms instead of one instant full-speed slam.)
inline int glideMsFor(const int targetAngles[8]) {
  int maxDelta = 0;
  for (int i = 0; i < 8; i++) maxDelta = max(maxDelta, abs(targetAngles[i] - currentServoAngles[i]));
  return max(150, maxDelta * 5 / 2);
}

// Smoothly fold ONLY the 4 foot servos (R4, R3, L3, L4) to horizontal (90°)
inline void smoothFoldFeetTo90(int durationMs = 700) {
  int targets[8];
  for (int i = 0; i < 4; i++) targets[i] = currentServoAngles[i];
  targets[R4] = 90;
  targets[R3] = 90;
  targets[L3] = 90;
  targets[L4] = 90;
  smoothMoveServosTo(targets, durationMs);
}

#endif // SESAME_MOVEMENT_COMMON_H

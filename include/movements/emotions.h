#ifndef SESAME_EMOTIONS_H
#define SESAME_EMOTIONS_H

#include "static-poses.h"

// ============================================================================
// --- EMOTION MOVES: happy, sad, angry, scared, love, curious, sleepy, surprised, shy ---
// ============================================================================
// An emotion is a short list of KEYFRAMES. A keyframe says, for each of the 4 legs:
//   lift  = how many degrees the foot is raised from standing   (0 = standing, 40 = crouching)
//   swing = how many degrees the hip swings forward              (negative = backward)
// plus how long the glide to that keyframe takes, and how long to hold still afterwards.
//
// You never write servo angles or worry about mirrored servos: the engine below turns
// "lift / swing" into the 8 servo angles (using STAND_POSE) and glides there.
//
// Leg order in every list is:  { front-right, rear-right, front-left, rear-left }
//
// Why this is safe for the servos (see CODE_MAP, "Rules that keep the servos alive"):
//   * every keyframe is a GLIDE, never an instant jump;
//   * a glide is never faster than ~3 ms per degree (an MG90S turns ~600 deg/s);
//   * feet never go below standing (lift is clamped to 0..EMO_MAX_LIFT), so they never press
//     into the 0 / 180 end-stop;
//   * every emotion starts from the stand pose and ends in it;
//   * the hips stay inside servoMinAngle / servoMaxAngle (the servo layer clamps them).
//
// How to add an emotion: copy a table below, change the numbers, add a run...Pose() function,
// then follow CODE_MAP.md section 7 (the recipe "Add a new pose").

struct EmoFrame {
  int8_t lift[4];      // foot raised by this many degrees (0..EMO_MAX_LIFT)
  int8_t swing[4];     // hip swung forward by this many degrees (negative = backward)
  uint16_t glideMs;    // time to glide to this keyframe
  uint16_t holdMs;     // then stay still this long
};

#define EMO_MAX_LIFT 55   // never fold a foot further than this: it would lift the body too low
#define EMO_MS_PER_DEG 3  // slowest allowed speed: 3 ms per degree (a servo manages ~1.7)

// Which servo belongs to which leg, and which way a positive number turns it.
static const uint8_t EMO_HIP[4]       = {R1, R2, L1, L2};
static const uint8_t EMO_FOOT[4]      = {R3, R4, L3, L4};
static const int8_t  EMO_HIP_SIGN[4]  = {+1, +1, -1, -1};   // +: leg swings forward
static const int8_t  EMO_FOOT_SIGN[4] = {-1, +1, +1, -1};   // +: foot lifts (R3/L4 are down at 180)

// Turn one keyframe into the 8 servo angles.
inline void emoTargets(const EmoFrame& f, int out[8]) {
  for (int i = 0; i < 8; i++) out[i] = STAND_POSE[i];
  for (int leg = 0; leg < 4; leg++) {
    int lift = constrain((int)f.lift[leg], 0, EMO_MAX_LIFT);
    int h = EMO_HIP[leg], ft = EMO_FOOT[leg];
    out[h]  = constrain(STAND_POSE[h]  + EMO_HIP_SIGN[leg]  * f.swing[leg], servoMinAngle[h],  servoMaxAngle[h]);
    out[ft] = constrain(STAND_POSE[ft] + EMO_FOOT_SIGN[leg] * lift,        servoMinAngle[ft], servoMaxAngle[ft]);
  }
}

// Play a list of keyframes: stand, glide through the frames, stand again.
// `name` is the command name: if the command changes meanwhile (a new button press), we stop.
inline void emoPlay(const char* name, const char* face, FaceAnimMode mode, const EmoFrame* frames, int count) {
  Serial.printf("EMOTION %s\n", name);
  setFaceWithMode(face, mode);
  runStandPose(0);
  delayWithFace(150);
  for (int i = 0; i < count; i++) {
    if (currentCommand != name) break;
    int t[8];
    emoTargets(frames[i], t);
    int maxDelta = 0;
    for (int k = 0; k < 8; k++) maxDelta = max(maxDelta, abs(t[k] - (int)currentServoAngles[k]));
    smoothMoveServosTo(t, max((int)frames[i].glideMs, maxDelta * EMO_MS_PER_DEG));   // never faster than the servo
    if (frames[i].holdMs) delayWithFace(frames[i].holdMs);
  }
  runStandPose(1);
  if (currentCommand == name) currentCommand = "";
}

// ---------------------------------------------------------------------------
// HAPPY: three little bounces, then a wagging bottom
// ---------------------------------------------------------------------------
inline void runHappyPose() {
  static const EmoFrame f[] = {
    //  lift (FR RR FL RL)   swing (FR RR FL RL)   glide  hold
    {{16, 16, 16, 16}, {0, 0, 0, 0}, 240, 0},
    {{ 0,  0,  0,  0}, {0, 0, 0, 0}, 240, 0},
    {{16, 16, 16, 16}, {0, 0, 0, 0}, 240, 0},
    {{ 0,  0,  0,  0}, {0, 0, 0, 0}, 240, 0},
    {{16, 16, 16, 16}, {0, 0, 0, 0}, 240, 0},
    {{ 0,  0,  0,  0}, {0, 0, 0, 0}, 240, 120},
    // wag: the rear legs sweep in opposite directions, the front stays low like a play-bow
    {{10, 0, 10, 0}, {0,  16, 0, -16}, 160, 0},
    {{10, 0, 10, 0}, {0, -16, 0,  16}, 160, 0},
    {{10, 0, 10, 0}, {0,  16, 0, -16}, 160, 0},
    {{10, 0, 10, 0}, {0, -16, 0,  16}, 160, 0},
    {{10, 0, 10, 0}, {0,  16, 0, -16}, 160, 0},
    {{10, 0, 10, 0}, {0, -16, 0,  16}, 160, 0},
  };
  emoPlay("happy", "happy", FACE_ANIM_LOOP, f, sizeof(f) / sizeof(f[0]));
}

// ---------------------------------------------------------------------------
// SAD: slowly sinks, sighs, stays low for a moment
// ---------------------------------------------------------------------------
inline void runSadPose() {
  static const EmoFrame f[] = {
    {{34, 26, 34, 26}, {-8, 0, -8, 0}, 1400, 900},     // droop, front legs drawn back
    {{42, 34, 42, 34}, {-8, 0, -8, 0},  900, 300},     // the sigh: a little lower ...
    {{34, 26, 34, 26}, {-8, 0, -8, 0},  800, 900},     // ... and back
    {{30, 22, 30, 22}, {-4, 0, -4, 0},  900, 600},     // slowly starts to recover
  };
  emoPlay("sad", "sad", FACE_ANIM_ONCE, f, sizeof(f) / sizeof(f[0]));
}

// ---------------------------------------------------------------------------
// ANGRY: leans forward, stomps each front foot twice, shakes with rage
// ---------------------------------------------------------------------------
inline void runAngryPose() {
  static const EmoFrame f[] = {
    {{22, 10, 22, 10}, {10, -8, 10, -8}, 500, 200},    // lean in, dig the rear legs in
    {{40, 10, 22, 10}, {10, -8, 10, -8}, 160, 0},      // right foot up ...
    {{22, 10, 22, 10}, {10, -8, 10, -8}, 120, 120},    // ... STOMP (it only drops 18 degrees)
    {{22, 10, 40, 10}, {10, -8, 10, -8}, 160, 0},      // left foot up ...
    {{22, 10, 22, 10}, {10, -8, 10, -8}, 120, 120},    // ... STOMP
    {{40, 10, 22, 10}, {10, -8, 10, -8}, 160, 0},
    {{22, 10, 22, 10}, {10, -8, 10, -8}, 120, 120},
    {{22, 10, 40, 10}, {10, -8, 10, -8}, 160, 0},
    {{22, 10, 22, 10}, {10, -8, 10, -8}, 120, 150},
    // shaking with rage: the front hips twist back and forth
    {{22, 10, 22, 10}, { 18, -8, -10, -8}, 90, 0},
    {{22, 10, 22, 10}, {-10, -8,  18, -8}, 90, 0},
    {{22, 10, 22, 10}, { 18, -8, -10, -8}, 90, 0},
    {{22, 10, 22, 10}, {-10, -8,  18, -8}, 90, 0},
    {{22, 10, 22, 10}, { 10, -8,  10, -8}, 120, 200},
  };
  emoPlay("angry", "angry", FACE_ANIM_LOOP, f, sizeof(f) / sizeof(f[0]));
}

// ---------------------------------------------------------------------------
// SCARED: shrinks, pulls its legs under the body, trembles, peeks out
// ---------------------------------------------------------------------------
inline void runScaredPose() {
  static const EmoFrame f[] = {
    {{34, 34, 34, 34}, {-14, 14, -14, 14}, 350, 150},  // recoil: legs tucked in
    // trembling: diagonal feet go up and down by 8 degrees
    {{30, 38, 38, 30}, {-14, 14, -14, 14}, 70, 0},
    {{38, 30, 30, 38}, {-14, 14, -14, 14}, 70, 0},
    {{30, 38, 38, 30}, {-14, 14, -14, 14}, 70, 0},
    {{38, 30, 30, 38}, {-14, 14, -14, 14}, 70, 0},
    {{30, 38, 38, 30}, {-14, 14, -14, 14}, 70, 0},
    {{38, 30, 30, 38}, {-14, 14, -14, 14}, 70, 0},
    {{30, 38, 38, 30}, {-14, 14, -14, 14}, 70, 0},
    {{38, 30, 30, 38}, {-14, 14, -14, 14}, 70, 0},
    {{30, 38, 38, 30}, {-14, 14, -14, 14}, 70, 0},
    {{38, 30, 30, 38}, {-14, 14, -14, 14}, 70, 0},
    {{34, 34, 34, 34}, {-14, 14, -14, 14}, 150, 300},
    {{22, 22, 22, 22}, { -6,  6,  -6,  6}, 700, 600},  // peeks out slowly
  };
  emoPlay("scared", "surprised", FACE_ANIM_LOOP, f, sizeof(f) / sizeof(f[0]));
}

// ---------------------------------------------------------------------------
// LOVE: sways slowly from side to side, then snuggles down
// ---------------------------------------------------------------------------
inline void runLovePose() {
  static const EmoFrame f[] = {
    {{ 0,  0, 14, 14}, {0, 0, 0, 0},  800, 200},       // lean to the right (left feet lifted)
    {{14, 14,  0,  0}, {0, 0, 0, 0}, 1000, 200},       // lean to the left
    {{ 0,  0, 14, 14}, {0, 0, 0, 0}, 1000, 200},
    {{14, 14,  0,  0}, {0, 0, 0, 0}, 1000, 200},
    {{24, 24, 24, 24}, {-6, 6, -6, 6}, 900, 900},      // snuggle down
  };
  emoPlay("love", "love", FACE_ANIM_LOOP, f, sizeof(f) / sizeof(f[0]));
}

// ---------------------------------------------------------------------------
// CURIOUS: nose up, tilts its head to one side, then the other, then sniffs
// ---------------------------------------------------------------------------
inline void runCuriousPose() {
  static const EmoFrame f[] = {
    {{ 0, 24,  0, 24}, {0, 0, 0, 0},  600, 500},       // rear low = nose up
    {{ 0, 24, 14, 24}, {0, 0, 0, 0},  500, 700},       // head tilt, one way
    {{14, 24,  0, 24}, {0, 0, 0, 0},  700, 700},       // head tilt, the other way
    {{ 0, 24,  0, 24}, {12, 0, 12, 0}, 300, 0},        // sniff: the front legs reach forward ...
    {{ 0, 24,  0, 24}, { 0, 0,  0, 0}, 300, 0},
    {{ 0, 24,  0, 24}, {12, 0, 12, 0}, 300, 0},
    {{ 0, 24,  0, 24}, { 0, 0,  0, 0}, 300, 300},      // ... twice
  };
  emoPlay("curious", "thinking", FACE_ANIM_LOOP, f, sizeof(f) / sizeof(f[0]));
}

// ---------------------------------------------------------------------------
// SLEEPY: settles down, nods off three times, then wakes with a start
// ---------------------------------------------------------------------------
inline void runSleepyPose() {
  static const EmoFrame f[] = {
    {{24, 24, 24, 24}, {0, 0, 0, 0}, 1600, 400},       // settle down
    {{40, 24, 40, 24}, {0, 0, 0, 0}, 1100, 100},       // head drops ...
    {{28, 24, 28, 24}, {0, 0, 0, 0},  500, 400},       // ... jerks back up
    {{46, 24, 46, 24}, {0, 0, 0, 0}, 1300, 100},       // drops further
    {{26, 24, 26, 24}, {0, 0, 0, 0},  400, 400},
    {{50, 26, 50, 26}, {0, 0, 0, 0}, 1600, 900},       // fast asleep
    {{ 0,  0,  0,  0}, {0, 0, 0, 0},  450, 300},       // startled awake
  };
  emoPlay("sleepy", "sleepy", FACE_ANIM_BOOMERANG, f, sizeof(f) / sizeof(f[0]));
}

// ---------------------------------------------------------------------------
// SURPRISED: a quick startled crouch, then looks up in wonder
// ---------------------------------------------------------------------------
inline void runSurprisedPose() {
  static const EmoFrame f[] = {
    {{22, 22, 22, 22}, {0, 0, 0, 0},  200, 100},       // startled flinch
    {{ 0, 28,  0, 28}, {0, 0, 0, 0},  400, 900},       // looks up
    {{ 8,  8,  8,  8}, {0, 0, 0, 0},  300, 200},       // double take
    {{ 0, 28,  0, 28}, {0, 0, 0, 0},  400, 500},
  };
  emoPlay("surprised", "surprised", FACE_ANIM_ONCE, f, sizeof(f) / sizeof(f[0]));
}

// ---------------------------------------------------------------------------
// SHY: YOUR PIECE (see the hints below). Until you write it the robot just says so.
// ---------------------------------------------------------------------------
inline void runShyPose() {
  // TODO(you): build a "shy" emotion out of 3 to 6 keyframes, like the tables above.
  //   Hints:
  //   * Shy = wants to hide but keeps peeking. Try: turn the body away (swing the front legs
  //     backward, e.g. {-12, 0, -12, 0}), lower the head (lift the FRONT feet 20..30 and keep the
  //     rear feet at 0..10), hold for a second, peek (a keyframe with a smaller lift), hide again.
  //   * Numbers to stay inside: lift 0..55, swing -25..+25, glideMs at least 3 per degree changed.
  //   * Copy the shape of runSadPose(): `static const EmoFrame f[] = { ... };` then
  //       emoPlay("shy", "cute", FACE_ANIM_ONCE, f, sizeof(f) / sizeof(f[0]));
  //   * Faces you can use: cute, sad, sleepy, love, thinking, confused, surprised, happy.
  //   * Then run  tools/property_tests/run.sh  (it checks your keyframes are gentle) and try it
  //     on the robot: web /cmd?pose=shy, or type  shy  in the serial monitor.
  Serial.println(F("SHY: not written yet (include/movements/emotions.h, runShyPose)"));
  if (currentCommand == "shy") currentCommand = "";
}

#endif // SESAME_EMOTIONS_H

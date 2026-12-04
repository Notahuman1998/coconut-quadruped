#ifndef SESAME_ALIVE_MODE_H
#define SESAME_ALIVE_MODE_H

// ============================================================================
// --- ALIVE MODE: THE ROBOT BEHAVES LIKE A SMALL PET ON ITS OWN ---
// ============================================================================
// When switched on (Brain tab, "be alive" by voice, or serial "alive on") and
// no command is running, the robot reacts to what its sensors feel:
//
//   picked up / tilted (IMU)  -> love face; happy wiggle when put back down
//   spun or shaken (gyro)     -> confused face, then a few dizzy "drunk" steps
//   a sudden loud sound (mic) -> startled flinch (at most every 6 s)
//   nothing for a while       -> random little antics (wiggle, tiptoe, twist...)
//   nobody around for 3 min   -> gets sleepy, lies down (then normal power
//                                saving takes over); a sound or touch wakes it
//
// Any normal command still works and simply pauses these reactions.
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "../movement-sequences.h"
#include "../imu-sensor.h"
#include "../sensors/mic-inmp441.h"
#include "../sensors/sound-commands.h"
#include "../voice/voice-control.h"

String aliveMood = "calm";        // for the web page: calm / curious / held / dizzy / startled / sleepy / asleep
bool aliveAsleep = false;

#ifdef SESAME_SIMULATION
inline void updateAliveMode() {}
#else

unsigned long aliveLastStimulusMs = 0;
unsigned long aliveNextAnticMs = 0;
unsigned long aliveHeldSinceMs = 0;
uint32_t aliveSeenBurstSeq = 0;
unsigned long aliveLastFlinchMs = 0;
bool aliveHeld = false;
bool aliveWasEnabled = false;
int aliveShakeFrames = 0;

inline void aliveScheduleAntic() {
  aliveNextAnticMs = millis() + ALIVE_ANTIC_MIN_MS + (unsigned long)random(ALIVE_ANTIC_MAX_MS - ALIVE_ANTIC_MIN_MS);
}

inline void aliveWake(const char* why) {
  aliveLastStimulusMs = millis();
  if (aliveAsleep) {
    aliveAsleep = false;
    Serial.printf("[Alive] Woke up (%s)\n", why);
    startCommand("stand");
    setFaceWithMode("happy", FACE_ANIM_ONCE);
  }
}

// Quick startled crouch-and-up (blocks ~0.4 s)
inline void aliveFlinch() {
  setFaceWithMode("surprised", FACE_ANIM_ONCE);
  const int down[8] = {135, 45, 45, 135, 30, 150, 30, 150};
  smoothMoveServosTo(down, 120);
  delayWithFace(160);
  runStandPose(0);
}

inline void updateAliveMode() {
  if (!aliveModeEnabled) { aliveWasEnabled = false; aliveMood = "off"; return; }
  unsigned long now = millis();
  if (!aliveWasEnabled) {
    aliveWasEnabled = true;
    aliveAsleep = false; aliveHeld = false; aliveShakeFrames = 0;
    aliveLastStimulusMs = now;
    aliveSeenBurstSeq = micBurstSeq;
    aliveScheduleAntic();
    aliveMood = "calm";
    Serial.println(F("[Alive] Alive mode ON"));
  }
  if (currentCommand != "" || (now - lastActivityMs) < SOUND_SETTLE_AFTER_MOVE_MS) {
    aliveSeenBurstSeq = micBurstSeq;       // busy (or our own motor noise): ignore sounds
    return;
  }

  // ---- 1. being held / tilted ----
  if (imuConnected) {
    bool tilted = imuTiltDeg > ALIVE_PICKUP_TILT_DEG;
    if (tilted && !aliveHeld) {
      if (aliveHeldSinceMs == 0) aliveHeldSinceMs = now;
      if (now - aliveHeldSinceMs > 300) {
        aliveHeld = true;
        aliveWake("picked up");
        aliveMood = "held";
        setFaceWithMode("love", FACE_ANIM_LOOP);
      }
    } else if (!tilted && aliveHeld) {
      if (imuTiltDeg < 15.0f) {
        aliveHeld = false; aliveHeldSinceMs = 0;
        aliveLastStimulusMs = now;
        aliveMood = "curious";
        startCommand("wiggle", 5000);        // happy to be back on the floor
        aliveScheduleAntic();
        return;
      }
    } else if (!tilted) {
      aliveHeldSinceMs = 0;
    }

    // ---- 2. spun / shaken ----
    if (imuGyroMag > ALIVE_SHAKE_DPS) aliveShakeFrames++;
    else if (aliveShakeFrames > 0 && !aliveHeld) {
      if (aliveShakeFrames >= 4 && imuGyroMag < 40.0f) {   // it stopped: now act dizzy
        aliveShakeFrames = 0;
        aliveWake("shaken");
        aliveMood = "dizzy";
        setFaceWithMode("confused", FACE_ANIM_LOOP);
        startCommand("drunk", 3500);
        aliveScheduleAntic();
        return;
      }
      if (imuGyroMag < 40.0f) aliveShakeFrames = 0;
    }
    if (aliveHeld) return;                   // no antics in the air
  }

  // ---- 3. sudden sound ----
  if (micBurstSeq != aliveSeenBurstSeq) {
    aliveSeenBurstSeq = micBurstSeq;
    bool wasAsleep = aliveAsleep;
    aliveWake("sound");
    if (!wasAsleep && now - aliveLastFlinchMs > 6000) {   // at most one flinch every 6 s
      aliveLastFlinchMs = now;
      aliveMood = "startled";
      aliveFlinch();
      aliveScheduleAntic();
    }
    return;
  }

  if (aliveAsleep) { aliveMood = "asleep"; return; }

  // ---- 4. nobody around -> sleep ----
  if (now - aliveLastStimulusMs > ALIVE_SLEEP_AFTER_MS) {
    Serial.println(F("[Alive] Nobody around... going to sleep."));
    aliveAsleep = true;
    aliveMood = "asleep";
    setFaceWithMode("sleepy", FACE_ANIM_BOOMERANG);
    startCommand("rest");
    return;
  }
  if (now - aliveLastStimulusMs > ALIVE_SLEEP_AFTER_MS * 2 / 3) aliveMood = "sleepy";
  else if (aliveMood != "curious") aliveMood = "calm";

  // ---- 5. random antics ----
  if ((long)(now - aliveNextAnticMs) >= 0) {
    static const char* const antics[] = {"wiggle", "twist", "tiptoe", "bow", "cute", "shrug", "salsa", "ripple", "bounce", "wave",
                                            "happy", "curious", "love", "sleepy"};
    static const unsigned long limitMs[] = {5000, 5000, 2200, 5000, 5000, 5000, 3500, 2500, 5000, 5000,
                                            8000, 8000, 9000, 10000};   // emotions are slow: give them time to finish
    int pick = random(sizeof(antics) / sizeof(antics[0]));
    Serial.printf("[Alive] Bored -> %s\n", antics[pick]);
    aliveMood = "curious";
    startCommand(antics[pick], limitMs[pick]);
    aliveScheduleAntic();
  }
}

#endif // SESAME_SIMULATION
#endif // SESAME_ALIVE_MODE_H

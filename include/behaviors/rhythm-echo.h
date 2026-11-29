#ifndef SESAME_RHYTHM_ECHO_H
#define SESAME_RHYTHM_ECHO_H

// ============================================================================
// --- RHYTHM ECHO ("echo"): CLAP A RHYTHM, THE ROBOT STOMPS IT BACK ---
// ============================================================================
// 1. Robot stands still and listens (thinking face).
// 2. You clap 2-12 times in any rhythm, then stay quiet for ~1.2 s.
// 3. Robot taps the same rhythm with its front feet (alternating right / left).
// 4. It listens again. Stops with any other command, or after 30 s of silence.
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "../movement-sequences.h"
#include "../sensors/mic-inmp441.h"

String echoStatus = "idle";
int echoLastCount = 0;

#ifdef SESAME_SIMULATION
inline void runRhythmEcho() { currentCommand = ""; }
#else

inline bool echoStomp(bool rightFoot) {
  // lift the front foot a little, then slam it down
  if (rightFoot) setServoAngleSync(R3, 180 - 40); else setServoAngleSync(L3, 0 + 40);
  if (!pressingCheck("echo", 75)) return false;
  if (rightFoot) setServoAngleSync(R3, 180); else setServoAngleSync(L3, 0);
  return true;
}

inline void runRhythmEcho() {
  Serial.println(F("RHYTHM ECHO (clap a rhythm!)"));
  const int MAX_CLAPS = 12;
  unsigned long times[MAX_CLAPS];

  while (currentCommand == "echo") {
    // ---- listen ----
    echoStatus = "listening";
    setFaceWithMode("thinking", FACE_ANIM_LOOP);
    runStandPose(0);
    if (!pressingCheck("echo", (int)SOUND_SETTLE_AFTER_MOVE_MS)) break;   // let our own noise die down
    uint32_t seq = micBurstSeq;
    int n = 0;
    unsigned long listenStart = millis();
    bool gotRhythm = false;
    while (true) {
      if (!pressingCheck("echo", 20)) { echoStatus = "idle"; return; }
      while (seq != micBurstSeq && n < MAX_CLAPS) {
        times[n++] = micBurstTimes[seq % MIC_BURST_RING];
        seq++;
        setFaceWithMode("surprised", FACE_ANIM_ONCE);
      }
      unsigned long now = millis();
      if (n >= 2 && now - times[n - 1] > 1200) { gotRhythm = true; break; }
      if (n == 1 && now - times[0] > 2500) { n = 0; setFaceWithMode("thinking", FACE_ANIM_LOOP); } // a single sound is not a rhythm
      if (n == 0 && now - listenStart > 30000) break;                                              // nobody is playing
    }
    if (!gotRhythm) break;

    // ---- play it back ----
    echoLastCount = n;
    echoStatus = "echoing " + String(n) + " claps";
    Serial.printf("[Echo] Heard %d claps -> stomping it back\n", n);
    setFaceWithMode("happy", FACE_ANIM_LOOP);
    if (!pressingCheck("echo", 350)) { echoStatus = "idle"; return; }
    unsigned long playStart = millis();
    for (int i = 0; i < n; i++) {
      unsigned long due = playStart + (times[i] - times[0]);
      while ((long)(millis() - due) < 0) { if (!pressingCheck("echo", 5)) { echoStatus = "idle"; return; } }
      if (!echoStomp(i % 2 == 0)) { echoStatus = "idle"; return; }
    }
    if (!pressingCheck("echo", 400)) { echoStatus = "idle"; return; }
  }
  echoStatus = "idle";
  runStandPose(1);
  if (currentCommand == "echo") currentCommand = "";
}

#endif // SESAME_SIMULATION
#endif // SESAME_RHYTHM_ECHO_H

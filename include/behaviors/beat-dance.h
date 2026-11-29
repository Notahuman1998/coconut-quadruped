#ifndef SESAME_BEAT_DANCE_H
#define SESAME_BEAT_DANCE_H

// ============================================================================
// --- BEAT DANCE ("beat"): LISTEN TO MUSIC, FIND THE TEMPO, DANCE ON THE BEAT ---
// ============================================================================
// 1. LISTEN : stand still for BEAT_LISTEN_MS (servos silent) while the mic task
//             records loudness every 16 ms.
// 2. TEMPO  : "onsets" are moments where the loudness jumps up (a drum hit).
//             The onset pattern is compared with itself shifted in time
//             (autocorrelation); the shift that lines up best is the beat
//             period. Only 60-185 BPM is searched.
// 3. DANCE  : BEAT_DANCE_BEATS beats of a move whose motion is locked to the
//             beat clock (computed from millis(), so it does not drift).
// 4. Repeat : listen again (re-syncs to the music), next move.
// Play music with a clear beat near the robot. Stops with any other command.
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "../movement-sequences.h"
#include "../sensors/mic-inmp441.h"

float beatBpm = 0.0f;            // last detected tempo (0 = none yet)
float beatConfidence = 0.0f;     // how clear the rhythm was
String beatStatus = "idle";      // for the web page

#ifdef SESAME_SIMULATION
inline void runBeatDance() { currentCommand = ""; }
#else

static const float BEAT_BLOCK_MS = 1000.0f * 256.0f / MIC_SAMPLE_RATE;   // 16 ms per loudness sample

// Finds the beat period (ms) and the time of the most recent beat. Returns false if no clear rhythm.
inline bool beatEstimateTempo(float &periodMs, unsigned long &lastBeatMs) {
  static float lvl[MIC_LEVEL_HIST], onset[MIC_LEVEL_HIST];
  int head = micLevelHistHead;
  unsigned long newestMs = micLastSampleMs;
  for (int i = 0; i < MIC_LEVEL_HIST; i++) lvl[i] = micLevelHist[(head + i) % MIC_LEVEL_HIST]; // oldest -> newest

  float total = 0.0f;
  onset[0] = 0.0f;
  for (int i = 1; i < MIC_LEVEL_HIST; i++) {
    float d = lvl[i] - lvl[i - 1];
    onset[i] = (d > 1.5f) ? d : 0.0f;          // only clear upward jumps (dB)
    total += onset[i];
  }
  if (total < 40.0f) { beatConfidence = 0.0f; return false; }   // basically silence

  const int lagMin = (int)(60000.0f / 185.0f / BEAT_BLOCK_MS);   // ~20 blocks
  const int lagMax = (int)(60000.0f / 60.0f / BEAT_BLOCK_MS);    // ~62 blocks
  float best = 0.0f, sum = 0.0f;
  int bestLag = 0, count = 0;
  static float ac[80];
  for (int lag = lagMin; lag <= lagMax; lag++) {
    float a = 0.0f;
    for (int i = lag; i < MIC_LEVEL_HIST; i++) a += onset[i] * onset[i - lag];
    a /= (MIC_LEVEL_HIST - lag);
    ac[lag] = a;
    sum += a; count++;
    if (a > best) { best = a; bestLag = lag; }
  }
  float mean = sum / count;
  beatConfidence = (mean > 1e-6f) ? best / mean : 0.0f;
  if (bestLag == 0 || beatConfidence < BEAT_MIN_CONFIDENCE) return false;

  // Prefer a comfortable dancing tempo: if half the lag (double tempo) is nearly as good and
  // the found tempo is slow, keep the slow one; if the tempo is very fast, use every 2nd beat.
  float lagF = (float)bestLag;
  if (bestLag > lagMin && bestLag < lagMax) {   // parabolic fine-tune between blocks
    float y0 = ac[bestLag - 1], y1 = ac[bestLag], y2 = ac[bestLag + 1];
    float denom = (y0 - 2.0f * y1 + y2);
    if (fabsf(denom) > 1e-9f) lagF += 0.5f * (y0 - y2) / denom;
  }
  periodMs = lagF * BEAT_BLOCK_MS;

  // Beat phase: fold all onsets onto one period and find where they pile up
  int bins = bestLag;
  static float fold[80];
  for (int b = 0; b < bins; b++) fold[b] = 0.0f;
  for (int i = 0; i < MIC_LEVEL_HIST; i++) {
    int fromEnd = MIC_LEVEL_HIST - 1 - i;                         // blocks before "now"
    int b = (int)fmodf((float)fromEnd, lagF);
    if (b >= 0 && b < bins) fold[b] += onset[i];
  }
  int bestBin = 0;
  for (int b = 1; b < bins; b++) if (fold[b] > fold[bestBin]) bestBin = b;
  lastBeatMs = newestMs - (unsigned long)(bestBin * BEAT_BLOCK_MS);
  beatBpm = 60000.0f / periodMs;
  return true;
}

// One dance frame. beatPos = beats since the dance started (fractional).
inline void beatDanceFrame(int move, float beatPos) {
  const float TWO_PI_F = 2.0f * (float)M_PI;
  float phase = TWO_PI_F * beatPos;
  const float noLift[4] = {0, 0, 0, 0};
  switch (move % 4) {
    case 0: {  // BOUNCE: body dips on every beat
      float dip = 26.0f * (0.5f + 0.5f * cosf(phase));
      const float crouch[4] = {dip, dip, dip, dip};
      applyCpgFramePerLeg(0.0f, GV_PHI_ALL, GV_DIR_NONE, 0.0f, noLift, crouch);
      break;
    }
    case 1: {  // SWAY: lean right on one beat, left on the next
      float roll = 22.0f * sinf(phase * 0.5f);
      const float crouch[4] = {constrain(12.0f + roll, 0.0f, 40.0f), constrain(12.0f - roll, 0.0f, 40.0f),
                               constrain(12.0f + roll, 0.0f, 40.0f), constrain(12.0f - roll, 0.0f, 40.0f)};
      applyCpgFramePerLeg(0.0f, GV_PHI_ALL, GV_DIR_NONE, 0.0f, noLift, crouch);
      break;
    }
    case 2: {  // TWIST: hips swing the body left/right, small bounce on the beat
      float dip = 10.0f * (0.5f + 0.5f * cosf(phase));
      for (int leg = 0; leg < 4; leg++) {
        int hip = (int)roundf(GV_HIP_CENTER[leg] + GV_HIP_FWD[leg] * GV_DIR_SPIN_L[leg] * 20.0f * sinf(phase * 0.5f));
        int foot = (int)roundf(GV_FOOT_GND[leg] + GV_FOOT_LIFT[leg] * dip);
        setServoAngleSync(GV_HIP_CH[leg], hip);
        setServoAngleSync(GV_FOOT_CH[leg], foot);
      }
      break;
    }
    default: { // SPIN STEPS: one step per beat, 4 beats left then 4 beats right
      bool left = ((int)(beatPos / 4.0f)) % 2 == 0;
      applyCpgFrame((float)M_PI * beatPos, GV_PHI_TROT, left ? GV_DIR_SPIN_L : GV_DIR_SPIN_R, 32.0f, 44.0f, 0.0f);
      break;
    }
  }
}

inline void runBeatDance() {
  Serial.println(F("BEAT DANCE (listening for music...)"));
  int move = 0;
  int misses = 0;

  while (currentCommand == "beat") {
    // ---- 1. listen, standing still ----
    beatStatus = "listening";
    setFaceWithMode("thinking", FACE_ANIM_LOOP);
    runStandPose(0);
    unsigned long t0 = millis();
    while (millis() - t0 < BEAT_LISTEN_MS) {
      if (!pressingCheck("beat", 20)) { beatStatus = "idle"; return; }
    }

    // ---- 2. tempo ----
    float periodMs = 0.0f;
    unsigned long lastBeat = 0;
    if (!beatEstimateTempo(periodMs, lastBeat)) {
      beatStatus = "no clear beat";
      Serial.printf("[Beat] No clear beat (confidence %.2f). Play music closer / louder.\n", beatConfidence);
      setFaceWithMode("confused", FACE_ANIM_ONCE);
      if (++misses >= 6) break;               // ~25 s without music -> give up
      continue;
    }
    misses = 0;
    Serial.printf("[Beat] %.0f BPM (confidence %.2f) -> dancing move %d\n", beatBpm, beatConfidence, move % 4);
    beatStatus = "dancing";
    setFaceWithMode((move % 2) ? "love" : "excited", FACE_ANIM_LOOP);

    // ---- 3. dance on the beat clock ----
    // start exactly on an upcoming beat
    unsigned long now = millis();
    float beatsSince = (float)(now - lastBeat) / periodMs;
    unsigned long danceStart = lastBeat + (unsigned long)(ceilf(beatsSince) * periodMs);
    while ((long)(millis() - danceStart) < 0) { if (!pressingCheck("beat", 5)) { beatStatus = "idle"; return; } }
    while (true) {
      float beatPos = (float)(millis() - danceStart) / periodMs;
      if (beatPos >= BEAT_DANCE_BEATS) break;
      beatDanceFrame(move, beatPos);
      if (!pressingCheck("beat", CPG_DT_MS)) { beatStatus = "idle"; return; }
    }
    move++;
  }
  beatStatus = "idle";
  runStandPose(1);
  if (currentCommand == "beat") currentCommand = "";
}

#endif // SESAME_SIMULATION
#endif // SESAME_BEAT_DANCE_H

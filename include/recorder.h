#ifndef SESAME_RECORDER_H
#define SESAME_RECORDER_H

// ============================================================================
// --- BEHAVIOR MACRO RECORDER & SAFE LEG-POSE KEYFRAME STUDIO ---
// ============================================================================
// Two kinds of steps live in ONE sequence (max REC_MAX_STEPS):
//
//   1. COMMAND steps  (REC_STEP_COMMAND)
//      Recorded automatically while "Recording" is ON: every command you send
//      from the Web UI (forward / left / rest / wave / cpg_trot / stop ...) is
//      logged together with HOW LONG it stayed active. Playback re-sends the
//      same commands with the same timing, so the robot mimics what you did.
//
//   2. KEYFRAME steps (REC_STEP_KEYFRAME)
//      "Virtual puppeteering": you pose the 8 joints with on-screen sliders
//      (clamped to servoMinAngle/servoMaxAngle in config.h) and capture a
//      snapshot. Playback glides between snapshots with the 50Hz cosine-eased
//      smoothMoveServosTo(), so no joint ever snaps or hits a hard-stop.
//
// Why NOT bend the legs by hand (kinesthetic teaching)?
//   SG90 / MG90S hobby servos do not report their position to the ESP32 (the
//   feedback potentiometer is internal), and back-driving an unpowered servo
//   forces the plastic gear train backwards through its full reduction ratio,
//   which strips teeth - the same failure mode that killed R4 and L3.
//
// The sequence is persisted to NVS Flash ("sesame_rec") so it survives reboots.
// Playback itself is implemented in command-processor.h (runRecordedSequence)
// because it needs executeActiveCommand().
// ============================================================================

#include <Arduino.h>
#include "config.h"

#ifndef SESAME_SIMULATION
#include <Preferences.h>
#endif

extern String currentCommand;

#define REC_MAX_STEPS        48
#define REC_CMD_LEN          22
#define REC_MAX_STEP_MS      60000UL  // Cap any single recorded step at 60s
#define REC_TRAILING_IDLE_MS 300UL    // Trim long idle at the very end of a recording
#define REC_DUP_MERGE_MS     250UL    // Merge duplicate touch+mouse events of the same command
#define REC_MIN_TRANSITION_MS 200     // Keyframe glide can never be faster than this (gear safety)
#define REC_STEP_DONE        "__rec_next" // Sentinel used to end a timed playback step

enum RecStepType : uint8_t {
  REC_STEP_COMMAND  = 0,
  REC_STEP_KEYFRAME = 1
};

struct RecStep {
  uint8_t  type;               // RecStepType
  char     cmd[REC_CMD_LEN];   // Command name ("" = idle / stop)
  uint8_t  ang[8];             // Keyframe joint angles (0..180)
  uint16_t transMs;            // Keyframe glide time
  uint32_t durMs;              // Command: active duration | Keyframe: hold time
};

RecStep recSteps[REC_MAX_STEPS];
int  recCount = 0;

bool recRecording = false;          // Logging user commands right now?
bool recPlaying = false;            // Playback in progress?
bool recLoop = false;               // Repeat playback until stopped?
volatile bool recAbortRequested = false; // User interrupted playback
int  recPlayIdx = -1;               // Step being played (for UI highlight)
unsigned long recStartMs = 0;       // When recording started
unsigned long recLastEventMs = 0;   // When the last command step began
unsigned long recStepDeadlineMs = 0; // Playback: when the current command step must end (0 = disarmed)

// Forward declaration (defined in command-processor.h)
void runRecordedSequence();

// ----------------------------------------------------------------------------
// NVS persistence
// ----------------------------------------------------------------------------
inline void saveRecording() {
#ifndef SESAME_SIMULATION
  Preferences prefs;
  prefs.begin("sesame_rec", false);
  prefs.putUChar("ver", 1);
  prefs.putInt("n", recCount);
  if (recCount > 0) {
    prefs.putBytes("seq", recSteps, sizeof(RecStep) * recCount);
  } else {
    prefs.remove("seq");
  }
  prefs.end();
#endif
}

inline void initRecorder() {
  recCount = 0;
#ifndef SESAME_SIMULATION
  Preferences prefs;
  prefs.begin("sesame_rec", true);
  uint8_t ver = prefs.getUChar("ver", 0);
  int n = prefs.getInt("n", 0);
  if (ver == 1 && n > 0 && n <= REC_MAX_STEPS &&
      prefs.getBytesLength("seq") == sizeof(RecStep) * (size_t)n) {
    prefs.getBytes("seq", recSteps, sizeof(RecStep) * n);
    recCount = n;
  }
  prefs.end();
#endif
  Serial.printf("[Recorder] Loaded %d saved step(s) from NVS.\n", recCount);
}

// ----------------------------------------------------------------------------
// Recording helpers
// ----------------------------------------------------------------------------
inline void recFinalizeLastCommandStep(unsigned long now) {
  if (recCount <= 0) return;
  RecStep &last = recSteps[recCount - 1];
  if (last.type != REC_STEP_COMMAND) return;
  unsigned long d = now - recLastEventMs;
  if (d > REC_MAX_STEP_MS) d = REC_MAX_STEP_MS;
  last.durMs = d;
}

inline void recorderStart() {
  recRecording = true;
  recCount = 0;
  recStartMs = millis();
  recLastEventMs = recStartMs;
  Serial.println(F("[Recorder] Recording started."));
}

inline void recorderStop() {
  if (!recRecording) return;
  unsigned long now = millis();
  recFinalizeLastCommandStep(now);
  // Trim long trailing idle so playback ends crisply
  if (recCount > 0) {
    RecStep &last = recSteps[recCount - 1];
    if (last.type == REC_STEP_COMMAND && last.cmd[0] == '\0' && last.durMs > REC_TRAILING_IDLE_MS) {
      last.durMs = REC_TRAILING_IDLE_MS;
    }
  }
  recRecording = false;
  saveRecording();
  Serial.printf("[Recorder] Recording stopped: %d step(s).\n", recCount);
}

inline bool recIsRecordableCommand(const String &cmd) {
  // Never record meta/playback/test-only commands
  if (cmd == "rec_play" || cmd == REC_STEP_DONE) return false;
  if (cmd.startsWith("sr_")) return false;
  return true;
}

// Called by every Web handler that changes currentCommand on behalf of the user.
// - While PLAYING: any new user command interrupts playback.
// - While RECORDING: logs the command with a timestamp.
inline void recorderOnUserCommand(const String &cmd) {
  if (recPlaying) {
    recAbortRequested = true;
    recStepDeadlineMs = 0;
  }
  if (!recRecording || !recIsRecordableCommand(cmd)) return;

  unsigned long now = millis();

  // Merge duplicate events (touchstart + mousedown fire the same command twice)
  if (recCount > 0) {
    RecStep &last = recSteps[recCount - 1];
    if (last.type == REC_STEP_COMMAND && cmd.equals(last.cmd) && (now - recLastEventMs) < REC_DUP_MERGE_MS) {
      return;
    }
  }

  // Skip a leading "stop" (robot is already idle when recording starts)
  if (recCount == 0 && cmd.length() == 0) {
    recLastEventMs = now;
    return;
  }

  recFinalizeLastCommandStep(now);

  if (recCount >= REC_MAX_STEPS) {
    Serial.println(F("[Recorder] Sequence full - auto-stopping recording."));
    recorderStop();
    return;
  }

  RecStep &s = recSteps[recCount++];
  memset(&s, 0, sizeof(RecStep));
  s.type = REC_STEP_COMMAND;
  strncpy(s.cmd, cmd.c_str(), REC_CMD_LEN - 1);
  s.durMs = 0;
  recLastEventMs = now;
}

// Append a keyframe from 8 angles (each clamped to the safe per-joint range).
inline bool recorderAddKeyframe(const int angles[8], int transMs, int holdMs) {
  if (recCount >= REC_MAX_STEPS) return false;
  if (recRecording) recFinalizeLastCommandStep(millis());
  RecStep &s = recSteps[recCount++];
  memset(&s, 0, sizeof(RecStep));
  s.type = REC_STEP_KEYFRAME;
  for (int i = 0; i < 8; i++) {
    s.ang[i] = (uint8_t)constrain(angles[i], servoMinAngle[i], servoMaxAngle[i]);
  }
  s.transMs = (uint16_t)constrain(transMs, REC_MIN_TRANSITION_MS, 5000);
  s.durMs = (uint32_t)constrain(holdMs, 0, 10000);
  if (recRecording) recLastEventMs = millis();
  saveRecording();
  return true;
}

inline void recorderUndo() {
  if (recCount <= 0) return;
  recCount--;
  if (recRecording) recLastEventMs = millis();
  saveRecording();
}

inline void recorderClear() {
  recCount = 0;
  if (recRecording) {
    recStartMs = millis();
    recLastEventMs = recStartMs;
  }
  saveRecording();
}

inline unsigned long recorderTotalMs() {
  unsigned long t = 0;
  for (int i = 0; i < recCount; i++) {
    t += recSteps[i].durMs;
    if (recSteps[i].type == REC_STEP_KEYFRAME) t += recSteps[i].transMs;
  }
  return t;
}

#endif // SESAME_RECORDER_H

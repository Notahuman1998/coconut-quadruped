#ifndef SESAME_MOVE_STUDIO_H
#define SESAME_MOVE_STUDIO_H

// ============================================================================
// --- BEGINNER STUDIO: CUSTOM MOVES + CONTROLLER MAPPING, WITH SERVO GUARDS ---
// ============================================================================
// The /studio web page (studio-page.h) lets anyone, without VS Code:
//   1. Move Maker:  pose the 8 joints with sliders, chain poses ("frames") into a
//                   move, save it in one of 8 slots ("my1".."my8"), play it.
//   2. Controller:  drag commands onto the Stadia controller's buttons, apply.
// Nothing is compiled: moves and the button map are DATA, saved in the robot's flash
// (NVS, namespace "coco_studio") and used immediately, also after a reboot.
//
// THE GUARDS live HERE, in the firmware, not in the web page (a page can be changed or
// bypassed; the robot checks everything it receives, every time it plays):
//   - Joint limits: hips stay inside servoMinAngle/servoMaxAngle (config.h); feet can
//     go fully down (standing) but never past STUDIO_FOOT_LIFT_MAX (away from the
//     servo's internal end-stop: see the broken-servo story in CHANGELOG 2026-11-29).
//   - Speed limit: every glide takes at least STUDIO_MIN_GLIDE_MS and at least
//     STUDIO_MS_PER_DEG ms per degree of the biggest joint change. 3 ms/deg = 333 deg/s,
//     well below an MG90S's ~600 deg/s, so it is always a real glide, never a slam.
//   - Size limits: max frames, loops, hold time and total play time.
//   - Every move starts from wherever the robot is (glide) and ends with a glide to
//     stand; "stop" works at any time; fall recovery still runs between frames.
//   - Only commands from STUDIO_COMMANDS can be put on a controller button (the hard
//     keyframe gaits and test modes are left out on purpose).
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "../movement-sequences.h"
#ifndef SESAME_SIMULATION
#include <Preferences.h>
#endif

// The guard numbers (STUDIO_MIN_GLIDE_MS, STUDIO_FOOT_LIFT_MAX, ...) are in config.h section 4b.
#define STUDIO_NAME_LEN      16
// Channel order everywhere: R1 R2 L1 L2 R4 R3 L3 L4 (channels 0..7). Stand pose: STAND_POSE (config.h).

// Safe range of each channel for studio moves
inline int studioMin(int ch) {
  if (ch == 5 || ch == 7) return 180 - STUDIO_FOOT_LIFT_MAX;      // R3, L4: 180 = down
  return servoMinAngle[ch];
}
inline int studioMax(int ch) {
  if (ch == 4 || ch == 6) return STUDIO_FOOT_LIFT_MAX;            // R4, L3: 0 = down
  return servoMaxAngle[ch];
}
inline int studioClamp(int ch, int a) { return constrain(a, studioMin(ch), studioMax(ch)); }

// The guard's speed rule: how long a glide from -> to must take at least
inline int studioMinGlideMs(const int from[8], const int to[8]) {
  int d = 0;
  for (int i = 0; i < 8; i++) d = max(d, abs(to[i] - from[i]));
  return max(STUDIO_MIN_GLIDE_MS, d * STUDIO_MS_PER_DEG);
}

struct StudioFrame { uint8_t a[8]; uint16_t ms; uint16_t hold; };
struct StudioMove {
  uint8_t used;
  uint8_t loops;
  uint8_t n;
  char name[STUDIO_NAME_LEN + 1];
  StudioFrame f[STUDIO_MAX_FRAMES];
};
StudioMove studioMoves[STUDIO_SLOTS];
int studioPoseTarget[8] = {135, 45, 45, 135, 0, 180, 0, 180};   // live slider preview

// ---- commands a beginner may put on a controller button ----
struct StudioCommand { const char* cmd; const char* label; };
static const StudioCommand STUDIO_COMMANDS[] = {
  {"none", "Nothing"}, {"stop", "Stop"}, {"stand", "Stand"}, {"rest", "Rest"}, {"pack", "Pack / fold"},
  {"wave", "Wave"}, {"wave_left", "Wave left"}, {"wave_right", "Wave right"}, {"dance", "Dance"},
  {"bow", "Bow"}, {"wiggle", "Wiggle"}, {"shake", "Shake"}, {"point", "Point"}, {"shrug", "Shrug"},
  {"cute", "Cute"}, {"swim", "Swim"}, {"twist", "Twist"}, {"party", "Party"}, {"salsa", "Salsa"},
  {"sprinkler", "Sprinkler"}, {"tiptoe", "Tiptoe"}, {"zombie", "Zombie"}, {"drunk", "Drunk walk"},
  {"happy", "Happy"}, {"sad", "Sad"}, {"angry", "Angry"}, {"scared", "Scared"}, {"love", "Love"},
  {"curious", "Curious"}, {"sleepy", "Sleepy"}, {"surprised", "Surprised"},
};
static const int STUDIO_COMMAND_COUNT = sizeof(STUDIO_COMMANDS) / sizeof(STUDIO_COMMANDS[0]);

inline bool studioCommandAllowed(const String& c) {
  for (int i = 0; i < STUDIO_COMMAND_COUNT; i++) if (c == STUDIO_COMMANDS[i].cmd) return true;
  if (c.length() == 3 && c.startsWith("my") && c[2] >= '1' && c[2] < '1' + STUDIO_SLOTS) return true;
  return false;
}

// ---- controller button map (used by gamepad/stadia-ble.h) ----
#define PAD_BUTTON_COUNT 15
static const char* const PAD_BUTTON_NAMES[PAD_BUTTON_COUNT] = {
  "A", "B", "X", "Y", "L1", "R1", "L2", "R2", "L3", "R3", "Menu", "Options", "Assistant", "Capture", "Stadia"};
static const char* const PAD_DEFAULT_CMDS[PAD_BUTTON_COUNT] = {
  "stand", "pack", "dance", "wave", "wave_left", "wave_right", "bow", "wiggle", "bow", "wiggle",
  "party", "shake", "cute", "point", "stop"};
char padCmd[PAD_BUTTON_COUNT][12];

// Last controller button pressed (shown live on the /studio page)
String studioLastPadButton = "";
unsigned long studioLastPadMs = 0;
inline bool stadiaPadConnected();   // gamepad/stadia-ble.h

// ============================================================================
// Storage (NVS)
// ============================================================================
inline void studioSaveSlot(int s) {
#ifndef SESAME_SIMULATION
  Preferences p; p.begin("coco_studio", false);
  char key[4] = {'m', (char)('1' + s), 0, 0};
  if (studioMoves[s].used) p.putBytes(key, &studioMoves[s], sizeof(StudioMove)); else p.remove(key);
  p.end();
#endif
}

inline String padMapToString() {
  String s;
  for (int i = 0; i < PAD_BUTTON_COUNT; i++) { if (i) s += ';'; s += PAD_BUTTON_NAMES[i]; s += '='; s += padCmd[i]; }
  return s;
}

inline void padMapSave() {
#ifndef SESAME_SIMULATION
  Preferences p; p.begin("coco_studio", false); p.putString("pad", padMapToString()); p.end();
#endif
}

// "A=stand;B=rest;..." -> padCmd. Unknown buttons / commands that are not allowed are skipped.
// Returns how many buttons were set.
inline int padMapFromString(const String& in) {
  int set = 0, start = 0;
  while (start < (int)in.length()) {
    int end = in.indexOf(';', start); if (end < 0) end = in.length();
    String pair = in.substring(start, end); start = end + 1;
    int eq = pair.indexOf('='); if (eq <= 0) continue;
    String btn = pair.substring(0, eq), cmd = pair.substring(eq + 1);
    btn.trim(); cmd.trim();
    if (!studioCommandAllowed(cmd)) continue;
    for (int i = 0; i < PAD_BUTTON_COUNT; i++)
      if (btn == PAD_BUTTON_NAMES[i]) { strlcpy(padCmd[i], cmd.c_str(), sizeof(padCmd[i])); set++; }
  }
  return set;
}

inline void padMapDefaults() { for (int i = 0; i < PAD_BUTTON_COUNT; i++) strlcpy(padCmd[i], PAD_DEFAULT_CMDS[i], sizeof(padCmd[i])); }

inline void initMoveStudio() {
  memset(studioMoves, 0, sizeof(studioMoves));
  padMapDefaults();
#ifndef SESAME_SIMULATION
  Preferences p; p.begin("coco_studio", true);
  int loaded = 0;
  for (int s = 0; s < STUDIO_SLOTS; s++) {
    char key[4] = {'m', (char)('1' + s), 0, 0};
    if (p.getBytesLength(key) == sizeof(StudioMove)) { p.getBytes(key, &studioMoves[s], sizeof(StudioMove)); loaded++; }
  }
  String pad = p.getString("pad", "");
  p.end();
  if (pad.length()) padMapFromString(pad);
  Serial.printf("[Studio] %d custom move(s) loaded. Beginner page: http://192.168.4.1/studio\n", loaded);
#endif
}

// ============================================================================
// Text format used by the web page:
//   name|loops|a0,a1,a2,a3,a4,a5,a6,a7,ms,hold;a0,...,hold;...
// studioParseMove() applies the guards and explains every change in `notes`.
// ============================================================================
inline bool studioParseMove(const String& data, StudioMove& m, String& notes) {
  memset(&m, 0, sizeof(m));
  int p1 = data.indexOf('|'), p2 = data.indexOf('|', p1 + 1);
  if (p1 < 0 || p2 < 0) { notes = "Bad format."; return false; }

  // name: letters, digits, space, - and _ only
  String raw = data.substring(0, p1); int k = 0;
  for (unsigned i = 0; i < raw.length() && k < STUDIO_NAME_LEN; i++) {
    char c = raw[i];
    if (isalnum((unsigned char)c) || c == ' ' || c == '-' || c == '_') m.name[k++] = c;
  }
  m.name[k] = 0;
  if (k == 0) strlcpy(m.name, "My move", sizeof(m.name));

  int loops = data.substring(p1 + 1, p2).toInt();
  m.loops = constrain(loops, 1, STUDIO_MAX_LOOPS);
  if (loops != m.loops) notes += "Repeats limited to " + String(m.loops) + ". ";

  String frames = data.substring(p2 + 1);
  int start = 0, clamped = 0, slowed = 0, dropped = 0;
  int prev[8]; memcpy(prev, STAND_POSE, sizeof(prev));
  while (start < (int)frames.length()) {
    int end = frames.indexOf(';', start); if (end < 0) end = frames.length();
    String f = frames.substring(start, end); start = end + 1;
    if (f.length() == 0) continue;
    int v[10], cnt = 0, s = 0;
    while (cnt < 10 && s <= (int)f.length()) {
      int c = f.indexOf(',', s); if (c < 0) c = f.length();
      v[cnt++] = f.substring(s, c).toInt(); s = c + 1;
    }
    if (cnt != 10) continue;
    if (m.n >= STUDIO_MAX_FRAMES) { dropped++; continue; }
    StudioFrame& fr = m.f[m.n];
    int a[8];
    for (int ch = 0; ch < 8; ch++) { a[ch] = studioClamp(ch, v[ch]); if (a[ch] != v[ch]) clamped++; fr.a[ch] = a[ch]; }
    int need = studioMinGlideMs(prev, a);
    int ms = constrain(v[8], 0, STUDIO_MAX_GLIDE_MS);
    if (ms < need) { ms = need; slowed++; }
    fr.ms = ms;
    fr.hold = constrain(v[9], 0, STUDIO_MAX_HOLD_MS);
    memcpy(prev, a, sizeof(prev));
    m.n++;
  }
  if (m.n == 0) { notes = "No frames: add at least one pose."; return false; }

  unsigned long one = 0;
  for (int i = 0; i < m.n; i++) one += m.f[i].ms + m.f[i].hold;
  while (m.loops > 1 && one * m.loops > STUDIO_MAX_TOTAL_MS) m.loops--;
  if (one * m.loops > STUDIO_MAX_TOTAL_MS) notes += "Very long move: it will be cut at 60 s. ";

  if (clamped) notes += String(clamped) + " joint angle(s) moved inside the safe range. ";
  if (slowed)  notes += String(slowed) + " frame(s) slowed down to a safe glide. ";
  if (dropped) notes += String(dropped) + " frame(s) dropped (max " + String(STUDIO_MAX_FRAMES) + "). ";
  m.used = 1;
  return true;
}

inline String studioMoveJson(int s) {
  const StudioMove& m = studioMoves[s];
  if (!m.used) return "null";
  String o = "{\"slot\":" + String(s + 1) + ",\"name\":\"" + String(m.name) + "\",\"loops\":" + String(m.loops) + ",\"frames\":[";
  for (int i = 0; i < m.n; i++) {
    if (i) o += ',';
    o += '[';
    for (int ch = 0; ch < 8; ch++) { o += String(m.f[i].a[ch]); o += ','; }
    o += String(m.f[i].ms) + "," + String(m.f[i].hold) + "]";
  }
  return o + "]}";
}

// ============================================================================
// Playing (runs from executeActiveCommand: "my1".."my8" and "studio_pose")
// ============================================================================
// Glide to a pose under the guards (limits + speed) from wherever the robot is now
inline void studioGlideTo(const uint8_t raw[8], int wishMs) {
  int target[8];
  for (int ch = 0; ch < 8; ch++) target[ch] = studioClamp(ch, raw[ch]);
  int ms = max(wishMs, studioMinGlideMs(currentServoAngles, target));
  smoothMoveServosTo(target, min(ms, STUDIO_MAX_GLIDE_MS + 2000));
}

inline void runCustomMove(int s) {
  String cmd = currentCommand;
  if (s < 0 || s >= STUDIO_SLOTS || !studioMoves[s].used) {
    Serial.printf("[Studio] Slot %d is empty.\n", s + 1);
    if (currentCommand == cmd) currentCommand = "";
    return;
  }
  const StudioMove& m = studioMoves[s];
  Serial.printf("[Studio] Playing \"%s\" (%d frames x %d)\n", m.name, m.n, m.loops);
  setFaceWithMode("excited", FACE_ANIM_LOOP);
  unsigned long t0 = millis();
  for (int l = 0; l < m.loops; l++) {
    for (int i = 0; i < m.n; i++) {
      studioGlideTo(m.f[i].a, m.f[i].ms);
      if (currentCommand != cmd || millis() - t0 > STUDIO_MAX_TOTAL_MS) { runStandPose(1); return; }
      if (m.f[i].hold > 0 && !pressingCheck(cmd, m.f[i].hold)) return;   // pressingCheck stands it up on stop
    }
  }
  runStandPose(1);
  if (currentCommand == cmd) currentCommand = "";
}

// Live slider preview: glide (guarded) to studioPoseTarget and stay there
inline void runStudioPose() {
  uint8_t raw[8];
  for (int ch = 0; ch < 8; ch++) raw[ch] = (uint8_t)constrain(studioPoseTarget[ch], 0, 180);
  studioGlideTo(raw, STUDIO_MIN_GLIDE_MS);
  if (currentCommand == "studio_pose") currentCommand = "";
}

#endif // SESAME_MOVE_STUDIO_H

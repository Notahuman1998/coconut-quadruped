// ============================================================================
// PROPERTY TESTS for the Coconut firmware. Runs on your laptop, no robot needed:
//
//     tools/property_tests/run.sh
//
// A PROPERTY is a rule that must hold for EVERY input ("a servo pulse never leaves the
// safe range"). An ordinary test checks a few inputs you thought of. A property test
// invents hundreds of random inputs, including nasty ones you would never think of, and
// checks the rule on each. When a rule breaks it prints the SMALLEST failing case it
// found, plus a seed so you can replay it. Every test below is named after a real bug
// from this project and says which one it guards. See README.md in this folder.
//
// How it works: the robot's REAL code (servo-controller.h, movements/, studio/) is compiled
// for the laptop. The only fake parts are the servo-driver chip (shim/Adafruit_PWMServoDriver.h,
// it just writes down every pulse with its time) and the clock (virtual, so nothing waits).
// ============================================================================
#define SESAME_SIMULATION
#define ARDUINO_XIAO_ESP32S3     // use the real robot's pin numbers from config.h
#define USE_PCA9685              // test the REAL PCA9685 servo code (config.h only enables it for the robot build)
#include <Arduino.h>
#include <cctype>
#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <string>
#include <vector>

unsigned long simNowMs = 0;
SimSerial Serial;
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include "config.h"

#if !defined(__APPLE__)
static size_t strlcpy(char* d, const char* s, size_t n) { size_t l = strlen(s); if (n) { size_t c = l >= n ? n - 1 : l; memcpy(d, s, c); d[c] = 0; } return l; }
#endif

// ---------------------------------------------------------------- the fake world
std::vector<PwmEvent> pwmLog;
TwoWire Wire;
static unsigned long cmdStartMs = 0, cmdLimitMs = 6000;

void delayWithFace(unsigned long ms) {
  simNowMs += ms;
  if (simNowMs - cmdStartMs > cmdLimitMs) currentCommand = "";   // a timed command running out, like on the robot
}
bool pressingCheck(String cmd, int ms) { delayWithFace(ms); return currentCommand == cmd; }
void setFace(const String&) {}
void setFaceMode(FaceAnimMode) {}
void setFaceWithMode(const String&, FaceAnimMode) {}
void enterIdle() {}

// The REAL servo code. setServoAngle is renamed so a wrapper can leave a marker in the log
// ("a move called setServoAngle directly"), which the wave test uses to find the swing.
#define setServoAngle realSetServoAngle
#include "servo-controller.h"
#undef setServoAngle
void setServoAngle(uint8_t ch, int a) { pwmLog.push_back({simNowMs, 3, ch, a, 0}); realSetServoAngle(ch, a); }

#include "movement-sequences.h"
#include "studio/move-studio.h"

static int initialCurrent[8], initialPoseTarget[8];   // captured before any test touches them

static void resetWorld() {
  simNowMs = 0; cmdStartMs = 0; cmdLimitMs = 6000;
  pwmLog.clear();
  for (int i = 0; i < 8; i++) { currentServoAngles[i] = STAND_POSE[i]; servoSubtrim[i] = 0; }
  servosRelaxed = false; currentCommand = ""; lastActivityMs = 0; motorCurrentDelay = 20;
  memset(studioMoves, 0, sizeof(studioMoves));
  padMapDefaults();
}

// ---------------------------------------------------------------- tiny property-test toolkit
struct Rng {                                   // seeded random numbers: the same seed always gives the same case
  uint64_t s;
  explicit Rng(uint64_t seed) : s(seed * 2685821657736338717ULL + 88172645463325252ULL) { if (!s) s = 1; for (int i = 0; i < 4; i++) next(); }
  uint64_t next() { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return s * 2685821657736338717ULL; }
  int range(int lo, int hi) { return lo + (int)(next() % (uint64_t)(hi - lo + 1)); }
  bool chance(int pct) { return range(0, 99) < pct; }
};
static std::string fmt(const char* f, ...) {
  char b[400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b;
}
typedef std::string (*PropFn)(Rng&, int);      // returns "" when the rule held, otherwise what went wrong
struct Prop { const char* name; const char* guards; PropFn fn; int maxSize; bool known; };

// ---------------------------------------------------------------- reading the fake chip's log
// An angle becomes a pulse of 580..2320 us (config.h); the PCA9685 counts it in 4096 ticks per 20 ms.
static bool isPulse(const PwmEvent& e) { return e.kind == 0 && !(e.a == 0 && e.b == 0); }
static int ticksOf(const PwmEvent& e) { return (e.b - e.a) & 0x0FFF; }
static double usOfTicks(int t) { return t * 20000.0 / 4096.0; }
static double angleOfTicks(int t) { return (usOfTicks(t) - SERVO_MIN_PULSE_US) * 180.0 / (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US); }
static int expectedTicks(int angle) { return (int)floor((SERVO_MIN_PULSE_US + angle * (double)(SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US) / 180.0) * 4096.0 / 20000.0); }
static bool isFoot(int ch) { return ch >= 4; }
static int footDown(int ch) { return (ch == 4 || ch == 6) ? 0 : 180; }       // R4, L3 are down at 0; R3, L4 at 180

// ============================================================================
// 1. PULSES: the servo is never asked for a pulse it cannot take
// ============================================================================
// BUG: the original code used 732..2929 us. Past ~2400 us the servo pushes against its
// internal end-stop and burns (R3/R4 were over-driven). Whatever angle anyone asks for
// (even 500 deg or -300 deg), plus any trim, the pulse must stay inside 500..2400 us.
static std::string propPulseRange(Rng& r, int size) {
  for (int i = 0; i < size * 4; i++) {
    int ch = r.range(0, 7), trim = r.range(-20, 20), angle = r.range(-400, 600);
    servoSubtrim[ch] = trim;
    pwmLog.clear();
    setServoAngleSync(ch, angle);
    if (pwmLog.empty()) return fmt("channel %d angle %d: no pulse was written", ch, angle);
    double us = usOfTicks(ticksOf(pwmLog.back()));
    if (us < 500 || us > 2400) return fmt("channel %d, angle asked %d, trim %d -> pulse %.0f us (safe range is 500..2400)", ch, angle, trim, us);
    if (currentServoAngles[ch] < servoMinAngle[ch] || currentServoAngles[ch] > servoMaxAngle[ch])
      return fmt("channel %d, angle asked %d -> stored angle %d is outside its joint limits", ch, angle, currentServoAngles[ch]);
  }
  return "";
}

// A bigger angle must never give a SMALLER pulse, and the pulse must follow the straight line
// between the pulse limits (so 90 deg really is the middle).
static std::string propPulseMapping(Rng& r, int size) {
  for (int i = 0; i < size * 3; i++) {
    int ch = r.range(0, 7), trim = r.range(-10, 10), a = r.range(0, 180), b = r.range(a, 180);
    servoSubtrim[ch] = trim;
    pwmLog.clear(); setServoAngleSync(ch, a); int ta = ticksOf(pwmLog.back());
    pwmLog.clear(); setServoAngleSync(ch, b); int tb = ticksOf(pwmLog.back());
    if (ta > tb) return fmt("channel %d: angle %d gave pulse %d ticks but the LARGER angle %d gave only %d", ch, a, ta, b, tb);
    int adj = constrain(constrain(a, servoMinAngle[ch], servoMaxAngle[ch]) + trim, servoMinAngle[ch], servoMaxAngle[ch]);
    if (abs(ta - expectedTicks(adj)) > 1) return fmt("channel %d angle %d trim %d: pulse %d ticks, a straight line says %d", ch, a, trim, ta, expectedTicks(adj));
  }
  return "";
}

// ============================================================================
// 2. WAKE-UP: after the 30 s relax the servos come back gently
// ============================================================================
// BUG: waking all 8 servos in the same instant was a big current spike. It reset the brain
// (and dropped Bluetooth and Wi-Fi), and jerked the gears. Also the servos went back to 90 deg
// at first. The rule: the first command after a relax wakes the chip, then switches the 8
// servos on ONE AT A TIME, feet first, >= 60 ms apart, each at its LAST angle. Only once.
static std::string propWake(Rng& r, int size) {
  int before[8];
  for (int ch = 0; ch < 8; ch++) { currentServoAngles[ch] = before[ch] = r.range(servoMinAngle[ch], servoMaxAngle[ch]); servoSubtrim[ch] = r.range(-10, 10); }
  relaxServos();
  pwmLog.clear();
  simNowMs = 5000;
  int firstCh = -1, firstAng = 0;
  for (int n = 0; n <= size; n++) {
    int ch = r.range(0, 7), ang = r.range(servoMinAngle[ch], servoMaxAngle[ch]);
    if (n == 0) { firstCh = ch; firstAng = ang; }
    if (r.chance(50)) setServoAngleSync(ch, ang); else setServoAngle(ch, ang);
  }
  std::vector<PwmEvent> ev;
  for (auto& e : pwmLog) if (e.kind != 3) ev.push_back(e);
  if (servosRelaxed) return "after a command the servos are still marked relaxed";
  if (ev.empty() || ev[0].kind != 1) return "the first thing after a relax was not a chip wake-up";
  int wakes = 0; for (auto& e : ev) if (e.kind == 1) wakes++;
  if (wakes != 1) return fmt("the chip was woken %d times (must be once)", wakes);
  static const int order[8] = {4, 5, 6, 7, 0, 1, 2, 3};
  if (ev.size() < 10) return "fewer than 8 servos were switched back on";
  for (int k = 0; k < 8; k++) {
    const PwmEvent& e = ev[1 + k];
    if (!isPulse(e) || e.ch != order[k]) return fmt("wake step %d switched on channel %d, expected %d (feet first: 4 5 6 7 then 0 1 2 3)", k, e.ch, order[k]);
    int want = expectedTicks(constrain(before[e.ch] + servoSubtrim[e.ch], servoMinAngle[e.ch], servoMaxAngle[e.ch]));
    if (abs(ticksOf(e) - want) > 1) return fmt("channel %d woke at pulse %d ticks but its last angle %d needs %d (it must NOT jump while waking)", e.ch, ticksOf(e), before[e.ch], want);
    if (k > 0 && e.t < ev[k].t + 60) return fmt("channels %d and %d were switched on only %lu ms apart (need >= 60)", order[k - 1], order[k], e.t - ev[k].t);
  }
  const PwmEvent& cmdPulse = ev[9];
  int adj = constrain(constrain(firstAng, servoMinAngle[firstCh], servoMaxAngle[firstCh]) + servoSubtrim[firstCh], servoMinAngle[firstCh], servoMaxAngle[firstCh]);
  if (!isPulse(cmdPulse) || cmdPulse.ch != firstCh || abs(ticksOf(cmdPulse) - expectedTicks(adj)) > 1)
    return fmt("the command (channel %d, angle %d) was lost or wrong after the wake-up", firstCh, firstAng);
  return "";
}

// ============================================================================
// 3. GLIDES: smoothMoveServosTo() really is a smooth ease-in/ease-out
// ============================================================================
// BUG: instant jumps slammed the feet into the floor at full speed (R4 / L3 broke). From ANY
// start pose to ANY target, over ANY duration: every servo ends exactly on the target, never goes
// backwards or overshoots, and no 20 ms step is bigger than a cosine ease allows.
static std::string propGlideShape(Rng& r, int size) {
  int s[8], t[8], maxDelta = 0;
  for (int ch = 0; ch < 8; ch++) {
    s[ch] = currentServoAngles[ch] = r.range(servoMinAngle[ch], servoMaxAngle[ch]);
    t[ch] = r.range(servoMinAngle[ch], servoMaxAngle[ch]);
    maxDelta = std::max(maxDelta, abs(t[ch] - s[ch]));
  }
  int dur = r.range(20, 150 + size * 90);
  smoothMoveServosTo(t, dur);
  int steps = std::max(1, dur / 20);
  bool quick = maxDelta <= 3;
  std::vector<double> seq[8];
  for (auto& e : pwmLog) if (isPulse(e)) seq[e.ch].push_back(angleOfTicks(ticksOf(e)));
  for (int ch = 0; ch < 8; ch++) {
    size_t want = quick ? 1 : (size_t)steps;
    if (seq[ch].size() != want) return fmt("channel %d: %zu writes, expected %zu (start %d target %d, %d ms)", ch, seq[ch].size(), want, s[ch], t[ch], dur);
    if (fabs(seq[ch].back() - t[ch]) > 1.0) return fmt("channel %d ended at %.1f instead of the target %d", ch, seq[ch].back(), t[ch]);
    int dir = (t[ch] > s[ch]) - (t[ch] < s[ch]);
    double bound = quick ? 4.0 : (M_PI / 2) * abs(t[ch] - s[ch]) / steps + 1.5, prev = s[ch];
    for (double v : seq[ch]) {
      double d = v - prev;
      if (dir > 0 && d < -1.0) return fmt("channel %d went BACKWARDS during a glide up (%d -> %d, %d ms)", ch, s[ch], t[ch], dur);
      if (dir < 0 && d > 1.0) return fmt("channel %d went BACKWARDS during a glide down (%d -> %d, %d ms)", ch, s[ch], t[ch], dur);
      if (dir == 0 && fabs(d) > 1.0) return fmt("channel %d moved although start == target (%d)", ch, s[ch]);
      if (fabs(d) > bound) return fmt("channel %d jumped %.1f deg in one 20 ms step (limit %.1f) going %d -> %d in %d ms", ch, fabs(d), bound, s[ch], t[ch], dur);
      prev = v;
    }
  }
  return "";
}

// ============================================================================
// 4. STUDIO GUARDS: whatever a beginner (or a hacked web page) sends, the robot stays safe
// ============================================================================
// The Studio lets anyone build moves in a browser. The guards must live in the firmware: feed
// it random text, including garbage, and the move that comes out always obeys every limit.
static const char* SAFE_COMMANDS_FORBIDDEN[] = {"trot", "bound", "pace", "crawl", "forward", "backward", "left", "right", "cpg_trot",
  "cpg_rev", "strafe_left", "strafe_right", "imu_rl", "imu_balance", "stress_test", "jump", "dead", "balance", "freaky", "pushup", "come", "rec_play", "lion", "vortex", "puppet"};

static std::string genStudio(Rng& r, int size) {
  if (r.chance(12)) {                                   // pure garbage
    std::string g; int n = r.range(0, size * 6);
    static const char* alpha = "abc XYZ019|;,-_=\t.:";
    for (int i = 0; i < n; i++) g += alpha[r.range(0, (int)strlen(alpha) - 1)];
    return g;
  }
  std::string s;
  int nl = r.range(0, 24);
  for (int i = 0; i < nl; i++) { char c = (char)r.range(32, 126); if (c == '|') c = '!'; s += c; }
  s += "|" + std::to_string(r.range(-5, 40)) + "|";
  int nf = r.range(0, size);
  for (int f = 0; f < nf; f++) {
    if (f) s += ";";
    int fields = r.chance(5) ? r.range(0, 12) : 10;     // sometimes the wrong number of fields
    for (int k = 0; k < fields; k++) {
      if (k) s += ",";
      if (r.chance(3)) { s += "x"; continue; }          // not a number
      if (k < 8) s += std::to_string(r.range(-100, 300));          // joint angles: wild
      else s += std::to_string(r.range(-500, 9000));               // glide ms / hold ms: wild
    }
  }
  return s;
}

static std::string propStudioParse(Rng& r, int size) {
  std::string txt = genStudio(r, size);
  StudioMove m; String notes;
  bool ok = studioParseMove(String(txt), m, notes);
  std::string ctx = " [input: \"" + txt.substr(0, 90) + (txt.size() > 90 ? "...\"]" : "\"]");
  if (!ok) return m.used ? "parse refused the text but the move is marked used" + ctx : "";
  if (!m.used) return "parse accepted the text but the move is not marked used" + ctx;
  if (m.n < 1 || m.n > STUDIO_MAX_FRAMES) return fmt("%d frames (limit %d)", m.n, STUDIO_MAX_FRAMES) + ctx;
  if (m.loops < 1 || m.loops > STUDIO_MAX_LOOPS) return fmt("%d repeats (limit %d)", m.loops, STUDIO_MAX_LOOPS) + ctx;
  size_t nameLen = strlen(m.name);
  if (nameLen == 0 || nameLen > STUDIO_NAME_LEN) return fmt("name length %zu", nameLen) + ctx;
  for (size_t i = 0; i < nameLen; i++) if (!isalnum((unsigned char)m.name[i]) && m.name[i] != ' ' && m.name[i] != '-' && m.name[i] != '_') return "the name keeps a strange character" + ctx;
  int prev[8]; memcpy(prev, STAND_POSE, sizeof prev);
  unsigned long one = 0;
  for (int i = 0; i < m.n; i++) {
    const StudioFrame& f = m.f[i];
    int maxDelta = 0;
    for (int ch = 0; ch < 8; ch++) {
      int a = f.a[ch];
      bool bad = a < servoMinAngle[ch] || a > servoMaxAngle[ch];
      if (ch == 4 || ch == 6) bad = bad || a > 165;                    // feet: never lifted past 165 (the end-stop is 180)
      if (ch == 5 || ch == 7) bad = bad || a < 180 - 165;
      if (bad) return fmt("frame %d channel %d has angle %d, outside the safe range", i, ch, a) + ctx;
      maxDelta = std::max(maxDelta, abs(a - prev[ch]));
    }
    int need = (int)ceil(std::max(250.0, 2.62 * maxDelta));            // 600 deg/s servo, cosine ease peaks at pi/2 x the average
    if ((int)f.ms < need || f.ms > 5000) return fmt("frame %d glide %d ms, but %d deg needs at least %d ms (max 5000)", i, f.ms, maxDelta, need) + ctx;
    if (f.hold > 3000) return fmt("frame %d holds %d ms (limit 3000)", i, f.hold) + ctx;
    for (int ch = 0; ch < 8; ch++) prev[ch] = f.a[ch];
    one += f.ms + f.hold;
  }
  if (m.loops > 1 && one * m.loops > 60000UL) return fmt("%d repeats of %lu ms = more than 60 s", m.loops, one) + ctx;
  return "";
}

// The Studio's speed guard itself: glide to ANY pose (even nonsense like 250 deg), asking for ANY
// time (even 0 ms), from anywhere. The joints stay in range, no 20 ms step is bigger than 12 deg
// (= 600 deg/s, the most an MG90S can do) and the glide takes at least the guarded time.
static std::string propStudioGlide(Rng& r, int) {
  uint8_t raw[8]; int maxDelta = 0;
  for (int ch = 0; ch < 8; ch++) {
    currentServoAngles[ch] = r.range(studioMin(ch), studioMax(ch));
    raw[ch] = (uint8_t)(r.chance(30) ? r.range(0, 255) : r.range(0, 180));
    maxDelta = std::max(maxDelta, abs(studioClamp(ch, raw[ch]) - currentServoAngles[ch]));
  }
  double prev[8]; for (int ch = 0; ch < 8; ch++) prev[ch] = currentServoAngles[ch];
  int wish = r.chance(30) ? 0 : r.range(0, 6000);
  studioGlideTo(raw, wish);
  for (auto& e : pwmLog) {
    if (!isPulse(e)) continue;
    double a = angleOfTicks(ticksOf(e));
    if (a < studioMin(e.ch) - 1.0 || a > studioMax(e.ch) + 1.0) return fmt("channel %d driven to %.1f, outside its Studio range %d..%d (asked %d)", e.ch, a, studioMin(e.ch), studioMax(e.ch), raw[e.ch]);
    if (fabs(a - prev[e.ch]) > 13.0) return fmt("channel %d jumped %.1f deg in one step (limit 12 + 1 for rounding) asking %d ms for %d deg", e.ch, fabs(a - prev[e.ch]), wish, maxDelta);
    prev[e.ch] = a;
  }
  double need = std::max(250.0, 2.62 * maxDelta);
  if (maxDelta > 3 && simNowMs + 20 < need) return fmt("a %d deg glide took only %lu ms (needs at least %.0f)", maxDelta, simNowMs, need);
  return "";
}

// PLAYING a saved move: it starts from wherever the robot is, never leaves the safe range, never jerks
// (no joint moves more than 15 deg in one 20 ms step), and ends standing. The limit is 15, not 12,
// because the final stand-up glide is glideMsFor()'s, which is slightly fast: see KNOWN below.
static std::string propStudioPlayback(Rng& r, int size) {
  std::string txt = genStudio(r, std::min(size, 6));
  StudioMove m; String notes;
  if (!studioParseMove(String(txt), m, notes)) return "";
  studioMoves[0] = m;
  double prev[8];
  for (int ch = 0; ch < 8; ch++) { currentServoAngles[ch] = r.range(studioMin(ch), studioMax(ch)); prev[ch] = currentServoAngles[ch]; }
  currentCommand = "my1"; cmdLimitMs = 1000000UL;
  runCustomMove(0);
  for (auto& e : pwmLog) {
    if (!isPulse(e)) continue;
    double a = angleOfTicks(ticksOf(e));
    if (a < studioMin(e.ch) - 1.0 || a > studioMax(e.ch) + 1.0) return fmt("channel %d was driven to %.1f, outside its Studio range %d..%d", e.ch, a, studioMin(e.ch), studioMax(e.ch));
    if (fabs(a - prev[e.ch]) > 15.0) return fmt("channel %d jumped %.1f deg in one step during playback", e.ch, fabs(a - prev[e.ch]));
    prev[e.ch] = a;
  }
  for (int ch = 0; ch < 8; ch++) if (fabs(prev[ch] - STAND_POSE[ch]) > 1.5) return fmt("the move did not end standing: channel %d is at %.1f, stand is %d", ch, prev[ch], STAND_POSE[ch]);
  if (currentCommand != "") return "the move did not finish (currentCommand still set)";
  return "";
}

// ============================================================================
// 5. CONTROLLER MAP: a button can only be given a safe command
// ============================================================================
// The hard keyframe gaits and test modes are kept off the buttons on purpose. Whatever text is
// applied, every button ends up with an allowed command, and a saved map survives a round trip.
static std::string propPadMap(Rng& r, int size) {
  std::vector<std::string> buttons, cmds;
  for (int i = 0; i < PAD_BUTTON_COUNT; i++) buttons.push_back(PAD_BUTTON_NAMES[i]);
  for (const char* b : {"Z", "", "a", " B", "L1 ", "Stadia2"}) buttons.push_back(b);
  for (int i = 0; i < STUDIO_COMMAND_COUNT; i++) cmds.push_back(STUDIO_COMMANDS[i].cmd);
  for (int i = 1; i <= STUDIO_SLOTS; i++) cmds.push_back("my" + std::to_string(i));
  for (const char* c : SAFE_COMMANDS_FORBIDDEN) cmds.push_back(c);
  for (const char* c : {"", "my9", "my0", "MY1", "wave;stop", "=", "wave left"}) cmds.push_back(c);
  std::string txt;
  for (int i = 0; i < size; i++) {
    if (i) txt += r.chance(90) ? ";" : (r.chance(50) ? ";;" : "");
    txt += buttons[r.range(0, (int)buttons.size() - 1)] + (r.chance(95) ? "=" : "") + cmds[r.range(0, (int)cmds.size() - 1)];
  }
  padMapDefaults();
  padMapFromString(String(txt));
  std::string ctx = " [text: \"" + txt.substr(0, 100) + "\"]";
  for (int i = 0; i < PAD_BUTTON_COUNT; i++)
    if (!studioCommandAllowed(String(padCmd[i]))) return fmt("button %s ended up with the NOT-allowed command '%s'", PAD_BUTTON_NAMES[i], padCmd[i]) + ctx;
  String saved = padMapToString();
  padMapDefaults();
  padMapFromString(saved);
  if (padMapToString() != saved) return "save -> load changed the map" + ctx;
  return "";
}

// Every allowed command must fit its 12-byte slot. A longer name would be cut and silently stop working.
static std::string propPadCommandsFit(Rng&, int) {
  for (int i = 0; i < STUDIO_COMMAND_COUNT; i++)
    if (strlen(STUDIO_COMMANDS[i].cmd) >= sizeof(padCmd[0])) return fmt("command '%s' is too long for a button slot (%zu bytes)", STUDIO_COMMANDS[i].cmd, sizeof(padCmd[0]));
  for (int i = 0; i < PAD_BUTTON_COUNT; i++)
    if (!studioCommandAllowed(String(PAD_DEFAULT_CMDS[i]))) return fmt("the default for button %s ('%s') is not an allowed command", PAD_BUTTON_NAMES[i], PAD_DEFAULT_CMDS[i]);
  return "";
}

// ============================================================================
// 6. THE WAVE: only the foot waves, nothing leaves the safe range
// ============================================================================
// You hated the energetic 3-leg wave: the hip must stay still and only the foot swings. And
// the foot never goes above WAVE_TOP (the old 180 end-stop broke legs). From ANY starting pose.
struct WaveCase { const char* name; void (*fn)(); int foot; int lo, hi; };
static void waveLeft() { runWaveSide(true); }
static void waveRight() { runWaveSide(false); }
static std::string propWave(Rng& r, int) {
  const WaveCase cases[] = {{"wave", runWavePose, L3, WAVE_BOTTOM, WAVE_TOP}, {"wave_left", waveLeft, L3, WAVE_BOTTOM, WAVE_TOP},
                            {"wave_right", waveRight, R3, 180 - WAVE_TOP, 180 - WAVE_BOTTOM}};
  for (const WaveCase& c : cases) {
    resetWorld();
    int startA[8];
    for (int ch = 0; ch < 8; ch++) startA[ch] = currentServoAngles[ch] = r.range(servoMinAngle[ch], servoMaxAngle[ch]);
    currentCommand = c.name;
    c.fn();
    int firstMarker = -1, lastPulse = -1;
    for (int i = 0; i < (int)pwmLog.size(); i++) {
      const PwmEvent& e = pwmLog[i];
      if (e.kind == 3) {
        if (firstMarker < 0) firstMarker = i;
        if (e.ch != c.foot) return fmt("%s: the swing moved channel %d, only the foot (channel %d) may swing", c.name, e.ch, c.foot);
        if (e.a < c.lo || e.a > c.hi) return fmt("%s: the swing asked for %d deg, outside %d..%d", c.name, e.a, c.lo, c.hi);
        lastPulse = i + 1;
      }
    }
    if (firstMarker < 0) return fmt("%s: no swing found", c.name);
    for (int i = firstMarker; i <= lastPulse && i < (int)pwmLog.size(); i++)
      if (isPulse(pwmLog[i]) && pwmLog[i].ch != c.foot) return fmt("%s: during the swing channel %d moved (the hip must stay still)", c.name, pwmLog[i].ch);
    for (auto& e : pwmLog) {
      if (!isPulse(e) || !isFoot(e.ch)) continue;
      double a = angleOfTicks(ticksOf(e)), lift = (footDown(e.ch) == 0) ? a : 180 - a;
      double started = (footDown(e.ch) == 0) ? startA[e.ch] : 180.0 - startA[e.ch];   // a foot that STARTED higher is just coming back down
      if (lift > std::max(165.0, started) + 1.0) return fmt("%s: foot channel %d was lifted to %.1f deg (limit 165, 180 is the end-stop)", c.name, e.ch, lift);
    }
  }
  return "";
}

// ============================================================================
// 7. NO GROUND HITS: a foot never slams into the floor
// ============================================================================
// BUG (the main killer of R4 / L3): a foot driven >= 45 deg toward the floor in ONE command,
// landing near "down", hits the ground at full speed under the robot's weight. Every move a
// beginner can start (the Studio's safe list) must be free of that, from stand, from rest, and
// from a random pose. New safe commands are forced into this test: it fails until you list them.
struct SafeCmd { const char* name; void (*fn)(); };
static void standFn() { runStandPose(1); }
static const SafeCmd SAFE[] = {
  {"stand", standFn}, {"rest", runRestPose}, {"pack", runPackPose}, {"wave", runWavePose}, {"wave_left", waveLeft},
  {"wave_right", waveRight}, {"dance", runDancePose}, {"bow", runBowPose}, {"wiggle", runWigglePose}, {"shake", runShakePose},
  {"point", runPointPose}, {"shrug", runShrugPose}, {"cute", runCutePose}, {"swim", runSwimPose}, {"twist", runTwistPose},
  {"party", runPartyGait}, {"salsa", runSalsaGait}, {"sprinkler", runSprinklerDance}, {"tiptoe", runTiptoeGait},
  {"zombie", runZombieGait}, {"drunk", runDrunkGait},
  {"happy", runHappyPose}, {"sad", runSadPose}, {"angry", runAngryPose}, {"scared", runScaredPose}, {"love", runLovePose},
  {"curious", runCuriousPose}, {"sleepy", runSleepyPose}, {"surprised", runSurprisedPose}, {"shy", runShyPose}};

// Safe-list moves that still contain a ground hit. They are tracked as KNOWN issues (bottom of
// this file) so the others stay guarded. Remove a name here when its move is fixed.
static const char* KNOWN_GROUND_HITS[] = {"sprinkler", "salsa", "tiptoe", "zombie", "drunk", nullptr};
static bool isKnownGroundHit(const char* name) {
  for (const char** k = KNOWN_GROUND_HITS; *k; k++) if (!strcmp(*k, name)) return true;
  return false;
}

// Run one command from `start` and describe the first foot slam it makes ("" = none)
static std::string commandGroundHit(const SafeCmd& s, const int start[8]) {
  resetWorld();
  double prev[8];
  for (int ch = 0; ch < 8; ch++) { currentServoAngles[ch] = start[ch]; prev[ch] = start[ch]; }
  currentCommand = s.name; cmdStartMs = 0;
  s.fn();
  for (auto& e : pwmLog) {
    if (!isPulse(e)) continue;
    double a = angleOfTicks(ticksOf(e));
    if (isFoot(e.ch)) {
      int down = footDown(e.ch);
      double gap = a - prev[e.ch];
      bool toward = down == 0 ? gap < 0 : gap > 0;
      if (fabs(gap) >= 45 && toward && fabs(a - down) <= 15) return fmt("'%s' slammed foot channel %d from %.0f to %.0f deg in one step", s.name, e.ch, prev[e.ch], a);
    }
    prev[e.ch] = a;
  }
  return "";
}

static std::string propNoGroundHits(Rng& r, int) {
  for (int i = 0; i < STUDIO_COMMAND_COUNT; i++) {
    const char* c = STUDIO_COMMANDS[i].cmd; bool found = false;
    if (!strcmp(c, "none") || !strcmp(c, "stop")) continue;
    for (const SafeCmd& s : SAFE) if (!strcmp(s.name, c)) found = true;
    if (!found) return fmt("the allowed command '%s' is not in this test's SAFE list: add it, so its moves get checked", c);
  }
  int startKind = r.range(0, 2);
  int start[8];
  for (int ch = 0; ch < 8; ch++) start[ch] = startKind == 0 ? STAND_POSE[ch] : startKind == 1 ? 90 : r.range(servoMinAngle[ch], servoMaxAngle[ch]);
  std::string bad;
  for (const SafeCmd& s : SAFE) {
    std::string hit = commandGroundHit(s, start);
    if (hit.empty() || isKnownGroundHit(s.name)) continue;
    bad += hit + "; ";
  }
  return bad.empty() ? "" : bad + fmt("(start kind %d)", startKind);
}

// ============================================================================
// 8. POWER-ON: the stand-up glide
// ============================================================================
// BUG: at power-on the servos used to jump to the stand pose. startupStandUp() assumes every servo
// is at 90 deg, wakes them, then glides to STAND_POSE over STARTUP_STAND_MS. That glide must be
// gentle from the assumed start AND from any real start pose, and end exactly on STAND_POSE.
static std::string propStandUp(Rng& r, int) {
  for (int ch = 0; ch < 8; ch++) currentServoAngles[ch] = r.chance(40) ? 90 : r.range(servoMinAngle[ch], servoMaxAngle[ch]);
  double prev[8]; for (int ch = 0; ch < 8; ch++) prev[ch] = currentServoAngles[ch];
  smoothMoveServosTo(STAND_POSE, STARTUP_STAND_MS);
  for (auto& e : pwmLog) {
    if (!isPulse(e)) continue;
    double a = angleOfTicks(ticksOf(e));
    if (fabs(a - prev[e.ch]) > 12.0) return fmt("channel %d moved %.1f deg in one 20 ms step while standing up (limit 12)", e.ch, fabs(a - prev[e.ch]));
    prev[e.ch] = a;
  }
  for (int ch = 0; ch < 8; ch++) if (fabs(prev[ch] - STAND_POSE[ch]) > 1.0) return fmt("channel %d ended at %.1f, not on STAND_POSE (%d)", ch, prev[ch], STAND_POSE[ch]);
  return "";
}

// ============================================================================
// 9. CONFIG: the numbers that make the guards work
// ============================================================================
static std::string propConfigSane(Rng&, int) {
  if (SERVO_MIN_PULSE_US < 500 || SERVO_MAX_PULSE_US > 2400) return fmt("pulse limits %d..%d us are outside the safe 500..2400", SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
  if (STUDIO_FOOT_LIFT_MAX > 165) return fmt("STUDIO_FOOT_LIFT_MAX is %d (must be <= 165: 180 is the end-stop)", STUDIO_FOOT_LIFT_MAX);
  if (WAVE_TOP > STUDIO_FOOT_LIFT_MAX) return fmt("WAVE_TOP %d is above the foot limit %d", WAVE_TOP, STUDIO_FOOT_LIFT_MAX);
  if (WAVE_TOP <= WAVE_BOTTOM) return "WAVE_TOP must be above WAVE_BOTTOM";
  if (WAVE_ENTER_MS < 275) return fmt("WAVE_ENTER_MS is %d: an MG90S needs about 275 ms for 165 deg, faster is a slam", WAVE_ENTER_MS);
  if (STUDIO_MIN_GLIDE_MS < 250) return fmt("STUDIO_MIN_GLIDE_MS is %d (< 250)", STUDIO_MIN_GLIDE_MS);
  double peak = (M_PI / 2) * 1000.0 / STUDIO_MS_PER_DEG;
  if (peak > 600) return fmt("STUDIO_MS_PER_DEG %d allows %.0f deg/s at the fastest point of a glide; an MG90S manages ~600", STUDIO_MS_PER_DEG, peak);
  // The free-fall shock absorber (config.h 6b): its knee bend must be a real bend, not a fold onto the floor,
  // and its thresholds must be ones the +-2 g tilt sensor can actually reach.
  if (SHOCK_CROUCH_LIFT < 10 || SHOCK_CROUCH_LIFT > 55) return fmt("SHOCK_CROUCH_LIFT is %d (must be 10..55)", SHOCK_CROUCH_LIFT);
  if (SHOCK_FREEFALL_G < 0.1 || SHOCK_FREEFALL_G > 0.7) return fmt("SHOCK_FREEFALL_G is %.2f (must be 0.1..0.7: 1.0 is standing still)", (double)SHOCK_FREEFALL_G);
  if (SHOCK_HARD_HIT_G < 2.0 || SHOCK_HARD_HIT_G > 3.4) return fmt("SHOCK_HARD_HIT_G is %.2f (must be 2.0..3.4: the sensor cannot show more than 3.46 g)", (double)SHOCK_HARD_HIT_G);
  for (int ch = 0; ch < 8; ch++) {
    if (STAND_POSE[ch] < servoMinAngle[ch] || STAND_POSE[ch] > servoMaxAngle[ch]) return fmt("STAND_POSE channel %d (%d) is outside its joint limits", ch, STAND_POSE[ch]);
    if (initialCurrent[ch] != STAND_POSE[ch]) return fmt("currentServoAngles starts at %d but STAND_POSE says %d for channel %d (two copies drifted apart)", initialCurrent[ch], STAND_POSE[ch], ch);
    if (initialPoseTarget[ch] != STAND_POSE[ch]) return fmt("the Studio's studioPoseTarget starts at %d but STAND_POSE says %d for channel %d", initialPoseTarget[ch], STAND_POSE[ch], ch);
  }
  return "";
}

// BUG: a button once shared GPIO 22 with the screen's SCL (blank screen AND a dead button).
// No GPIO may have two jobs. (Add new pins to these lists.)
static std::string propPinsUnique(Rng&, int) {
  struct Pin { const char* name; int gpio; };
  const Pin robot[] = {{"I2C_SDA", I2C_SDA}, {"I2C_SCL", I2C_SCL}, {"MIC_PIN_SCK", MIC_PIN_SCK}, {"MIC_PIN_WS", MIC_PIN_WS}, {"MIC_PIN_SD", MIC_PIN_SD},
                       {"SPEAKER_PIN_OUT", SPEAKER_PIN_OUT}, {"SPEAKER_PIN_ENABLE", SPEAKER_PIN_ENABLE}, {"TOUCH_PIN", TOUCH_PIN}, {"PULSE_PROBE_PIN", PULSE_PROBE_PIN}};
  const Pin atech[] = {{"GRID_L_A", ATECH_GRID_L_PIN_A}, {"GRID_L_B", ATECH_GRID_L_PIN_B}, {"GRID_R_A", ATECH_GRID_R_PIN_A}, {"GRID_R_B", ATECH_GRID_R_PIN_B},
                       {"BTN_L", ATECH_BTN_L_PIN}, {"BTN_L_LED", ATECH_BTN_L_LED}, {"BTN_R", ATECH_BTN_R_PIN}, {"BTN_R_LED", ATECH_BTN_R_LED},
                       {"TFT_SCLK", ATECH_TFT_SCLK}, {"TFT_CS", ATECH_TFT_CS}, {"TFT_MOSI", ATECH_TFT_MOSI}, {"TFT_DC", ATECH_TFT_DC},
                       {"IMU_SDA", ATECH_IMU_SDA}, {"IMU_SCL", ATECH_IMU_SCL}, {"SPK_LRCLK", ATECH_SPK_LRCLK}, {"SPK_BCLK", ATECH_SPK_BCLK}, {"SPK_DIN", ATECH_SPK_DIN},
                       {"MIC_LR", ATECH_MIC_LR}, {"MIC_WS", ATECH_MIC_WS}, {"MIC_SCK", ATECH_MIC_SCK}, {"MIC_SD", ATECH_MIC_SD}};
  for (int i = 0; i < (int)(sizeof robot / sizeof robot[0]); i++) for (int j = i + 1; j < (int)(sizeof robot / sizeof robot[0]); j++)
    if (robot[i].gpio == robot[j].gpio) return fmt("robot: %s and %s are both GPIO %d", robot[i].name, robot[j].name, robot[i].gpio);
  for (int i = 0; i < (int)(sizeof atech / sizeof atech[0]); i++) for (int j = i + 1; j < (int)(sizeof atech / sizeof atech[0]); j++)
    if (atech[i].gpio == atech[j].gpio) return fmt("Atech remote: %s and %s are both GPIO %d", atech[i].name, atech[j].name, atech[i].gpio);
  return "";
}

// ============================================================================
// KNOWN ISSUES: rules we agreed on that the robot does NOT satisfy yet.
// They are expected to fail. When you fix one, the runner says "FIXED": delete it from the list.
// ============================================================================
// Feet standing on the very end of the pulse range (0 / 180 deg = 580 / 2320 us): R4 and L3 at 0,
// R3 and L4 at 180, right next to the servo's internal hard stop, all day. See CHANGELOG 2026-11-29.
static std::string knownEndStops(Rng&, int) {
  for (int ch = 4; ch < 8; ch++)
    if (STAND_POSE[ch] < 3 || STAND_POSE[ch] > 177) return fmt("foot channel %d stands at %d deg, on the servo's end-stop (pulse %d us). Stand a few degrees off it, with a subtrim.", ch, STAND_POSE[ch], STAND_POSE[ch] < 90 ? SERVO_MIN_PULSE_US : SERVO_MAX_PULSE_US);
  return "";
}

// A cosine glide's fastest point is pi/2 times its average speed. An MG90S tops out near
// 600 deg/s = 12 deg per 20 ms step. Two glides the firmware starts itself go faster than that.
static double fastestStep(void (*fn)(), const int start[8]) {
  resetWorld();
  double prev[8]; for (int ch = 0; ch < 8; ch++) { currentServoAngles[ch] = start[ch]; prev[ch] = start[ch]; }
  currentCommand = "x"; fn();
  double worst = 0; bool direct = false;
  for (auto& e : pwmLog) {
    if (e.kind == 3) { direct = true; continue; }
    if (!isPulse(e)) continue;
    double a = angleOfTicks(ticksOf(e));
    if (!direct) worst = std::max(worst, fabs(a - prev[e.ch]));
    prev[e.ch] = a; direct = false;
  }
  return worst;
}
// Safe-list moves that snap a foot onto the floor. sprinkler does it in the middle of the move, every
// click (a lifted foot drops 48 deg in one step). salsa, tiptoe, zombie and drunk are fine from standing but
// apply their first frame instantly, so from rest (feet at 90) they slam. Fix idea: glide into the first frame.
static std::string knownGroundHits(Rng&, int) {
  const int rest[8] = {90, 90, 90, 90, 90, 90, 90, 90};
  std::string still, fixed;
  for (const char** k = KNOWN_GROUND_HITS; *k; k++)
    for (const SafeCmd& s : SAFE) {
      if (strcmp(s.name, *k)) continue;
      std::string hit = commandGroundHit(s, rest);
      if (hit.empty()) hit = commandGroundHit(s, STAND_POSE);
      if (hit.empty()) fixed += std::string(*k) + " "; else still += hit + "; ";
    }
  if (still.empty()) return "";
  return still + (fixed.empty() ? "" : "(already fixed, remove from KNOWN_GROUND_HITS: " + fixed + ")");
}

static void standFromRest() { runStandPose(0); }
static void waveEntryOnly() { runWavePose(); }
static std::string knownGlidesTooFast(Rng&, int) {
  const int rest[8] = {90, 90, 90, 90, 90, 90, 90, 90};
  double a = fastestStep(standFromRest, rest), b = fastestStep(waveEntryOnly, STAND_POSE);
  std::string out;
  if (a > 12.5) out += fmt("standing up from rest: %.1f deg per 20 ms step (servo limit ~12). glideMsFor() uses 2.5 ms/deg and its comment promises 0->180 in 600 ms, but 180*2.5 = 450. ", a);
  if (b > 12.5) out += fmt("wave entry (WAVE_ENTER_MS %d): %.1f deg per 20 ms step (servo limit ~12). ", WAVE_ENTER_MS, b);
  return out;
}

// ============================================================================
// ============================================================================
// 10. EMOTIONS: the new happy / sad / angry ... moves stay gentle
// ============================================================================
// Rules for every emotion (include/movements/emotions.h), including the ones you write yourself:
//   * no joint moves faster than a servo can turn (12 deg per 20 ms step);
//   * no foot is folded further than EMO_MAX_LIFT (the body would lie on the floor);
//   * it ends standing and clears its command;
//   * if the command is cancelled or times out halfway, it still ends standing, promptly.
struct EmoCmd { const char* name; void (*fn)(); };
static const EmoCmd EMOTIONS[] = {
  {"happy", runHappyPose}, {"sad", runSadPose}, {"angry", runAngryPose}, {"scared", runScaredPose}, {"love", runLovePose},
  {"curious", runCuriousPose}, {"sleepy", runSleepyPose}, {"surprised", runSurprisedPose}, {"shy", runShyPose}};

static std::string propEmotions(Rng& r, int) {
  for (const EmoCmd& e : EMOTIONS) {
    bool cut = r.chance(50);                                   // half the runs are cancelled partway
    int limit = cut ? r.range(200, 4000) : 1000000;
    resetWorld();
    cmdLimitMs = limit; cmdStartMs = 0; currentCommand = e.name;
    double prev[8]; for (int ch = 0; ch < 8; ch++) prev[ch] = STAND_POSE[ch];
    e.fn();
    for (auto& ev : pwmLog) {
      if (!isPulse(ev)) continue;
      double a = angleOfTicks(ticksOf(ev));
      if (fabs(a - prev[ev.ch]) > 12.0) return fmt("'%s': channel %d moved %.1f deg in one 20 ms step (a servo manages 12)", e.name, ev.ch, fabs(a - prev[ev.ch]));
      if (isFoot(ev.ch) && fabs(a - footDown(ev.ch)) > EMO_MAX_LIFT + 15.0 && !cut) return fmt("'%s': foot channel %d folded to %.0f deg, further than EMO_MAX_LIFT", e.name, ev.ch, a);
      prev[ev.ch] = a;
    }
    for (int ch = 0; ch < 8; ch++) if (fabs(prev[ch] - STAND_POSE[ch]) > 1.5) return fmt("'%s'%s did not end standing: channel %d is at %.1f, stand is %d", e.name, cut ? " (cut short)" : "", ch, prev[ch], STAND_POSE[ch]);
    if (currentCommand != "" && !cut) return fmt("'%s' did not clear its command when it finished", e.name);
    if (cut && simNowMs > (unsigned long)limit + 2500) return fmt("'%s' kept going %lu ms after it was cancelled at %d ms", e.name, simNowMs - limit, limit);
  }
  return "";
}

static const Prop PROPS[] = {
  {"pulses_stay_in_safe_range", "original 732-2929 us range over-drove R3/R4 past the servo's end-stop", propPulseRange, 30, false},
  {"pulse_follows_the_angle", "angle -> pulse is a straight, increasing line between the limits", propPulseMapping, 30, false},
  {"wake_is_gentle", "all 8 servos switched on at once = current spike that reset the brain", propWake, 6, false},
  {"glides_are_smooth", "instant jumps slammed the feet into the floor (R4 / L3 broke)", propGlideShape, 30, false},
  {"studio_guards_hold", "the Studio must stay safe whatever text it is sent", propStudioParse, 40, false},
  {"studio_glide_is_guarded", "the speed + range guard: nonsense poses and 0 ms requests still glide safely", propStudioGlide, 1, false},
  {"studio_playback_is_gentle", "a saved move glides, stays in range, ends standing", propStudioPlayback, 40, false},
  {"pad_map_only_safe_commands", "buttons may only get safe commands; save -> load is lossless", propPadMap, 30, false},
  {"pad_commands_fit_their_slot", "a command longer than 11 characters would be cut and silently stop working", propPadCommandsFit, 1, false},
  {"wave_only_moves_the_foot", "the energetic 3-leg wave you rejected; the 180 deg end-stop", propWave, 1, false},
  {"no_ground_hits", "a foot slammed into the floor under the robot's weight (the R4 / L3 killer)", propNoGroundHits, 1, false},
  {"stand_up_is_a_glide", "the power-on jerk", propStandUp, 1, false},
  {"config_is_sane", "guard numbers and the single STAND_POSE (it used to have 8 copies)", propConfigSane, 1, false},
  {"no_pin_used_twice", "button on GPIO 22 = the screen's SCL: blank screen and dead button", propPinsUnique, 1, false},
  {"emotions_are_gentle", "the emotion moves (happy, sad, angry ...) glide, stay low-risk, end standing and stop when cancelled", propEmotions, 1, false},
  {"KNOWN feet_not_on_end_stops", "R3 / L4 stand on the hard stop (0 / 180 deg)", knownEndStops, 1, true},
  {"KNOWN safe_moves_that_slam", "sprinkler drops a foot 48 deg every click; salsa/tiptoe/zombie/drunk snap their feet when started from rest", knownGroundHits, 1, true},
  {"KNOWN glides_not_faster_than_servo", "stand-up and wave entry command more than an MG90S can follow", knownGlidesTooFast, 1, true},
};

static std::string runOnce(const Prop& p, uint64_t seed, int size) { Rng r(seed); resetWorld(); return p.fn(r, size); }

int main(int argc, char** argv) {
  memcpy(initialCurrent, currentServoAngles, sizeof initialCurrent);
  memcpy(initialPoseTarget, studioPoseTarget, sizeof initialPoseTarget);
  int cases = 300; uint64_t onlySeed = 0; int onlySize = 0; std::string filter;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "--cases" && i + 1 < argc) cases = atoi(argv[++i]);
    else if (a == "--seed" && i + 1 < argc) onlySeed = strtoull(argv[++i], nullptr, 10);
    else if (a == "--size" && i + 1 < argc) onlySize = atoi(argv[++i]);
    else filter = a;
  }
  int fails = 0, passes = 0, known = 0;
  for (const Prop& p : PROPS) {
    if (!filter.empty() && std::string(p.name).find(filter) == std::string::npos) continue;
    if (onlySeed) {                                              // replay one case
      std::string why = runOnce(p, onlySeed, onlySize ? onlySize : 1);
      printf("%s %s: %s\n", why.empty() ? "PASS" : "FAIL", p.name, why.c_str());
      continue;
    }
    std::string why; uint64_t badSeed = 0; int badSize = 0;
    for (int c = 0; c < cases && why.empty(); c++) {
      uint64_t seed = 1000 + (uint64_t)c * 7919;
      int size = 1 + (int)((int64_t)c * p.maxSize / cases);        // small cases first, bigger ones later
      why = runOnce(p, seed, size);
      if (!why.empty()) { badSeed = seed; badSize = size; }
    }
    if (!why.empty()) {                                            // shrink: the smallest size that still fails with this seed
      for (int sz = 1; sz < badSize; sz++) { std::string w = runOnce(p, badSeed, sz); if (!w.empty()) { why = w; badSize = sz; break; } }
    }
    if (p.known) {
      known++;
      if (why.empty()) printf("FIXED  %s  passed every case: the bug is gone, remove it from the KNOWN list\n", p.name);
      else printf("KNOWN  %s\n         still failing, as expected: %s\n", p.name, why.c_str());
    } else if (why.empty()) {
      passes++; printf("PASS   %-30s %d cases   guards: %s\n", p.name, cases, p.guards);
    } else {
      fails++;
      printf("FAIL   %s\n         %s\n         guards: %s\n         replay: props %s --seed %llu --size %d\n", p.name, why.c_str(), p.guards, p.name, (unsigned long long)badSeed, badSize);
    }
  }
  if (!onlySeed) printf("\n%d passed, %d FAILED, %d known issue(s) still open\n", passes, fails, known);
  return fails ? 1 : 0;
}

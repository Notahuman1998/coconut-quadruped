// ============================================================================
// SERVO STRESS REPLAY: runs the robot's real movement code on the laptop and
// measures how hard each servo gets hit. No robot needed.
//
//   build + run:  tools/servo_stress/run.sh
//
// How it works
//   The real include/movements/*.h files are compiled against a tiny fake
//   Arduino (shim/Arduino.h). Every setServoAngle() call is caught here. A simple
//   servo model (MG90S at ~5 V: about 600 deg/s, no load) follows each command,
//   so we know where the horn REALLY is when the next command arrives.
//
// What counts as damage (the usual ways micro-servo gears die)
//   SLAM        one command asks for a >= 45 deg move at once -> the motor runs
//               flat out and the gears take the full shock when it stops.
//   GROUND HIT  a FOOT slams >= 45 deg toward the floor and ends near "down":
//               the foot hits the ground at full speed and catches the body.
//   REVERSE     the target flips direction while the horn is still moving fast
//               (>= 20 deg away): the motor is braked and reversed at once.
//   END-STOP    time spent commanded to 0 or 180 deg exactly (the pulse ends,
//               closest to the servo's internal hard stop).
// ============================================================================
#define SESAME_SIMULATION
#include <Arduino.h>
#include <vector>
#include <map>
#include <algorithm>

unsigned long simNowMs = 0;
SimSerial Serial;

#include "config.h"
#include "movement-sequences.h"

// ---------------------------------------------------------------- servo model
static const float SERVO_DEG_PER_MS = 0.6f;     // ~0.1 s per 60 deg
static const int SLAM_DEG = 45, BIG_SLAM_DEG = 120, REVERSE_GAP_DEG = 20;
// "down" angle of each foot channel (R4=4, R3=5, L3=6, L4=7); hips have none
static const int FOOT_DOWN[8] = {-1, -1, -1, -1, 0, 180, 0, 180};
static const char* NAMES[8] = {"R1", "R2", "L1", "L2", "R4", "R3", "L3", "L4"};

struct Stats {
  long writes = 0, slams = 0, bigSlams = 0, groundHits = 0, reversals = 0;
  double degrees = 0, endStopMs = 0;
  void add(const Stats& o, double w = 1.0) {
    writes += o.writes * w; slams += lround(o.slams * w); bigSlams += lround(o.bigSlams * w);
    groundHits += lround(o.groundHits * w); reversals += lround(o.reversals * w);
    degrees += o.degrees * w; endStopMs += o.endStopMs * w;
  }
};

static float physical[8];     // where the horn really is
static int target[8];         // last commanded angle
static Stats st[8];
static unsigned long lastAdvanceMs = 0;

static void advanceTo(unsigned long now) {
  unsigned long dt = now - lastAdvanceMs;
  if (dt == 0) return;
  for (int i = 0; i < 8; i++) {
    float gap = target[i] - physical[i];
    float step = SERVO_DEG_PER_MS * dt;
    float moved = fabsf(gap) <= step ? gap : (gap > 0 ? step : -step);
    physical[i] += moved;
    st[i].degrees += fabsf(moved);
    if (i >= 4 && (target[i] == 0 || target[i] == 180)) st[i].endStopMs += dt;
  }
  lastAdvanceMs = now;
}

static void commandServo(uint8_t ch, int angle) {
  if (ch >= 8) return;
  advanceTo(simNowMs);
  int safe = constrain(angle, servoMinAngle[ch], servoMaxAngle[ch]);
  currentServoAngles[ch] = safe;
  float gap = safe - physical[ch];
  float oldGap = target[ch] - physical[ch];
  Stats& s = st[ch];
  s.writes++;
  if (fabsf(gap) >= SLAM_DEG) s.slams++;
  if (fabsf(gap) >= BIG_SLAM_DEG) s.bigSlams++;
  if (fabsf(oldGap) >= REVERSE_GAP_DEG && gap * oldGap < 0) s.reversals++;
  if (FOOT_DOWN[ch] >= 0 && fabsf(gap) >= SLAM_DEG) {
    bool towardFloor = (FOOT_DOWN[ch] == 0) ? gap < 0 : gap > 0;
    if (towardFloor && abs(safe - FOOT_DOWN[ch]) <= 15) s.groundHits++;
  }
  target[ch] = safe;
}

// ------------------------------------------- what the movement code calls
void setServoAngle(uint8_t ch, int angle) { commandServo(ch, angle); simNowMs += motorCurrentDelay; }
void setServoAngleSync(uint8_t ch, int angle) { commandServo(ch, angle); }

static unsigned long cmdStartMs = 0, cmdLimitMs = 6000;
void delayWithFace(unsigned long ms) {
  simNowMs += ms;
  advanceTo(simNowMs);
  if (simNowMs - cmdStartMs > cmdLimitMs) currentCommand = "";   // like a timed command running out
}
bool pressingCheck(String cmd, int ms) { delayWithFace(ms); return currentCommand == cmd; }
void relaxServos() { servosRelaxed = true; }
void setFace(const String&) {}
void setFaceMode(FaceAnimMode) {}
void setFaceWithMode(const String&, FaceAnimMode) {}
void enterIdle() {}

// ---------------------------------------------------------------- commands
struct Cmd { const char* name; void (*fn)(); };
static void standFromRest() { runStandPose(1); }
static void waveL() { runWaveSide(true); }
static void waveR() { runWaveSide(false); }
static void standCmd() { runStandPose(1); }
static const Cmd CMDS[] = {
  {"stand", standCmd}, {"stand_from_rest", standFromRest},
  {"wave", runWavePose}, {"wave_left", waveL}, {"wave_right", waveR},
  {"dance", runDancePose}, {"point", runPointPose}, {"pushup", runPushupPose}, {"bow", runBowPose},
  {"cute", runCutePose}, {"freaky", runFreakyPose}, {"shake", runShakePose}, {"shrug", runShrugPose},
  {"dead", runDeadPose}, {"balance", runBalancePose}, {"wiggle", runWigglePose}, {"twist", runTwistPose},
  {"bounce", runBouncePose}, {"jump", runJumpPose},
  {"happy", runHappyPose}, {"sad", runSadPose}, {"angry", runAngryPose}, {"scared", runScaredPose}, {"love", runLovePose},
  {"curious", runCuriousPose}, {"sleepy", runSleepyPose}, {"surprised", runSurprisedPose}, {"rest", runRestPose}, {"pack", runPackPose},
  {"swim", runSwimPose}, {"worm", runWormPose}, {"crab", runCrabPose},
  {"forward", runWalkPose}, {"backward", runWalkBackward}, {"left", runTurnLeft}, {"right", runTurnRight},
  {"trot", runTrotGait}, {"bound", runBoundGait}, {"pace", runPaceGait}, {"crawl", runCrawlGait},
  {"strafe_left", runStrafeLeft}, {"strafe_right", runStrafeRight}, {"moonwalk", runMoonwalk},
  {"prowl", runProwlGait}, {"cpg_trot", runCpgTrotGait}, {"cpg_rev", runCpgReverseGait},
  {"lion", runLionSprintGait}, {"spin_left", runSpinLeft}, {"spin_right", runSpinRight},
  {"vortex", runVortexSpin}, {"figure8", runFigure8Gait}, {"boxing", runShadowBoxerGait},
  {"stomp", runDinoStompGait}, {"drunk", runDrunkGait}, {"party", runPartyGait},
  {"army_crawl", runArmyCrawlGait}, {"ripple", runRippleGait}, {"tiptoe", runTiptoeGait},
  {"limp", runLimpGait}, {"zombie", runZombieGait}, {"salsa", runSalsaGait}, {"sprinkler", runSprinklerDance},
};

static const int* STAND = STAND_POSE;   // config.h section 4
static void resetPose(const int pose[8]) {
  for (int i = 0; i < 8; i++) { physical[i] = target[i] = currentServoAngles[i] = pose[i]; st[i] = Stats(); }
  lastAdvanceMs = simNowMs;
}

static std::map<std::string, std::vector<Stats>> results;

static void runOne(const Cmd& c) {
  static const int REST[8] = {90, 90, 90, 90, 90, 90, 90, 90};
  resetPose(strcmp(c.name, "stand_from_rest") == 0 ? REST : STAND);
  currentCommand = c.name;
  cmdStartMs = simNowMs;
  c.fn();
  delayWithFace(400);                      // let the last move finish
  currentCommand = "";
  results[c.name] = std::vector<Stats>(st, st + 8);
}

// ------------------------------------------------------------------ report
static void printTable(const char* title, const std::vector<Stats>& s, const char* unit) {
  printf("\n%s\n", title);
  printf("  servo | slams>=45 | big>=120 | ground hits | reversals | degrees | end-stop s %s\n", unit);
  for (int i = 0; i < 8; i++)
    printf("  %-5s | %9ld | %8ld | %11ld | %9ld | %7.0f | %8.1f\n", NAMES[i], s[i].slams, s[i].bigSlams,
           s[i].groundHits, s[i].reversals, s[i].degrees, s[i].endStopMs / 1000.0);
}

// Score = how much one command abuses a servo (ground hits hurt most)
static double score(const Stats& s) { return s.groundHits * 3.0 + s.bigSlams * 2.0 + s.slams + s.reversals * 1.5; }

int main(int argc, char** argv) {
  srand(1);
  bool verbose = argc > 1 && !strcmp(argv[1], "-v");
  for (const Cmd& c : CMDS) runOne(c);

  // 1. Every command once: which servos does each one hit?
  printf("=== SERVO STRESS REPLAY (real movement code, simulated MG90S at ~600 deg/s) ===\n");
  printf("\nPer command: stress score per FOOT (ground hit x3, big slam x2, slam x1, reversal x1.5)\n");
  printf("  %-16s %6s %6s %6s %6s   notes\n", "command", "R4", "L3", "R3", "L4");
  std::vector<Stats> once(8);
  for (const Cmd& c : CMDS) {
    auto& r = results[c.name];
    for (int i = 0; i < 8; i++) once[i].add(r[i]);
    double a = score(r[4]), b = score(r[6]), m1 = score(r[5]), m2 = score(r[7]);
    double pair = a + b, mirror = m1 + m2;
    const char* note = (pair >= mirror + 4) ? "<-- hits R4/L3 more" : (mirror >= pair + 4) ? "hits R3/L4 more" : "";
    if (verbose || pair + mirror > 0)
      printf("  %-16s %6.0f %6.0f %6.0f %6.0f   %s\n", c.name, a, b, m1, m2, note);
  }
  printTable("Total, every command run once:", once, "");

  // 2. A play session like at the hackathon. EDIT THESE COUNTS to match how you really used it.
  struct Use { const char* name; int times; } session[] = {
    {"stand_from_rest", 20},  // waking up after the 30 s idle relax / rest
    {"wave", 25},             // voice "hello"/"say hi", web button, alive-mode antic
    {"wave_left", 25}, {"wave_right", 25},   // controller PET taps, Coconut Says, games
    {"dance", 10}, {"point", 5}, {"cute", 5}, {"shake", 5}, {"bow", 8}, {"wiggle", 10},
    {"cpg_trot", 15}, {"spin_left", 8}, {"spin_right", 8}, {"cpg_rev", 5}, {"party", 4},
  };
  std::vector<Stats> sess(8);
  printf("\nSession mix used (edit in stress.cpp):");
  for (auto& u : session) { printf(" %s x%d,", u.name, u.times); for (int i = 0; i < 8; i++) sess[i].add(results[u.name][i], u.times); }
  printf("\n");
  printTable("One hackathon-style play session:", sess, "");

  // 3. Ranking
  printf("\nRanking for that session (higher = more abuse):\n");
  std::vector<std::pair<double, int>> rank;
  for (int i = 0; i < 8; i++) rank.push_back({score(sess[i]), i});
  std::sort(rank.rbegin(), rank.rend());
  for (auto& r : rank) printf("  %-3s %7.0f %s\n", NAMES[r.second], r.first, (r.second == 4 || r.second == 6) ? "  <-- broke" : "");

  // 4. Where the R4 / L3 ground hits come from
  for (int ch : {4, 6}) {
    printf("\nWho causes %s's ground hits in the session:\n", NAMES[ch]);
    for (auto& u : session) {
      long g = results[u.name][ch].groundHits * u.times;
      if (g > 0) printf("  %-16s %5ld\n", u.name, g);
    }
  }
  return 0;
}

#ifndef COCONUT_REMOTE_GAMES_H
#define COCONUT_REMOTE_GAMES_H

// ============================================================================
// --- GAME MODE: FOUR GAMES PLAYED WITH THE CONTROLLER AND THE ROBOT ---
// ============================================================================
// Menu:  LEFT tap = next game,  RIGHT tap = choose.   Both buttons = leave GAME mode.
// After choosing:  LEFT = "show me how" (a short hands-on guide),  RIGHT = just play.
//
//  1. QUICK DRAW (2 players, one button each). Coconut teases, then BOWS and the
//     controller shouts DRAW. First to press wins the point and Coconut waves at
//     them. Press too early = the other player scores. First to 3 wins.
//  2. COCONUT SAYS (1 player). Coconut shows a growing list of moves. Repeat it:
//     LEFT button, RIGHT button, SHAKE, and TILT forward / back / left / right
//     (7 moves). Coconut copies every move you make on your turn.
//  3. RED LIGHT, GREEN LIGHT (1 player). Music + Coconut asleep = tap L, R, L, R
//     to run. Music stops + Coconut stands up = FREEZE: no pressing, no moving.
//  4. HOT POTATO (any number). Pass the controller around while it ticks faster
//     and faster. Whoever holds it at the BOOM loses.
//  5. TILT MATCH (1 player). The left light grid shows a target dot. Tilt the
//     controller until your dot (right grid) matches it. Coconut leans with you. 30 s.
//  6. WHACK-A-LIGHT (1 player). A grid lights up: press the button on that side,
//     fast. Wrong side costs a point. 30 s.
//  7. WAKE UP! (everyone). Coconut is asleep. Shout and clap at the controller's
//     microphone until it wakes up. Fastest time wins.
//
//  8. DON'T WAKE (everyone). Coconut sleeps. Sneak past by tapping L, R, L, R -
//     but the microphone is listening: too much noise and Coconut wakes up angry.
//
// The controller waits for the robot: the robot reports which move it is doing,
// so the game only goes on when the move has really finished (robotDone()).
//
// This file is included by main.cpp after its globals (tft, spk, imu, sendCommand...).
// Everything is a small state machine: nothing here may block the main loop.
// ============================================================================

#include <Preferences.h>

enum GameId : uint8_t { GAME_QUICKDRAW = 0, GAME_SAYS, GAME_REDLIGHT, GAME_POTATO, GAME_TILT, GAME_WHACK, GAME_WAKE, GAME_SNEAK, GAME_COUNT };
static const char* const GAME_NAMES[GAME_COUNT] = {"QUICK DRAW", "COCONUT SAYS", "RED LIGHT", "HOT POTATO", "TILT MATCH", "WHACK-A-LIGHT", "WAKE UP!", "DON'T WAKE"};
static const char* const GAME_HINTS[GAME_COUNT] = {"2 players", "memory", "tap + freeze", "pass it on!", "tilt to the dot", "fast fingers", "be LOUD", "be QUIET"};

// What the screen and the LED grids show. Each game fills this in every loop.
struct GameView {
  char big[10];            // large line (max 8 characters)
  char l2[18], l3[18];     // two small lines (max 17 characters)
  uint16_t bigColor;
  float bar;               // 0..1 progress bar, < 0 = no bar
  CtrlColor colL, colR;    // LED grid colours
  uint8_t litL, litR;      // how many of the 9 LEDs are on
  int8_t dotL, dotR;       // >= 0: show ONE dot at this LED cell (row * 3 + col) instead of litL / litR
  uint8_t shape;           // 1 top row, 2 bottom row, 3 left column, 4 right column (both grids, colour colL), 0 = off
  char hint[18];           // bottom line (shown when there is no bar)
};
static GameView gv;

static Preferences gamePrefs;
enum GamePhase : uint8_t { PH_MENU, PH_ASK, PH_GUIDE, PH_PLAY };
static GamePhase gamePhase = PH_MENU;
static bool gamePlaying = false;          // true from "choose" until back in the menu
static int8_t gameTurnLight = -1;         // button lights: 1 = white "your turn", 0 = dark "wait", -1 = normal
static uint8_t gameSel = 0, gameState = 0, guidePage = 0;
static bool guidePageSent = false;
static char robotLastCmd[16] = "";
static unsigned long robotSentAt = 0;
static bool robotSeen = false;
static int whackBest = 0, tiltBest = 0;
static unsigned long wakeBestMs = 0;
static unsigned long gameT0 = 0;                 // when the current state started
static char gameThenCmd[16] = "";                // robot command to send a little later
static unsigned long gameThenAt = 0;
static int saysBest = 0;
static unsigned long redBestMs = 0;

static const CtrlColor GC_OFF{0, 0, 0}, GC_WHITE{255, 255, 255}, GC_RED{255, 0, 0}, GC_GREEN{0, 255, 60},
                       GC_YELLOW{255, 200, 0}, GC_CYAN{0, 200, 255}, GC_PINK{255, 40, 200};

static void gameSet(uint8_t state, unsigned long now) { gameState = state; gameT0 = now; }
static void gameText(const char* big, uint16_t color, const char* l2 = "", const char* l3 = "") {
  strlcpy(gv.big, big, sizeof(gv.big)); gv.bigColor = color;
  strlcpy(gv.l2, l2, sizeof(gv.l2)); strlcpy(gv.l3, l3, sizeof(gv.l3));
}
static void gameGrids(CtrlColor l, uint8_t nl, CtrlColor r, uint8_t nr) { gv.colL = l; gv.litL = nl; gv.colR = r; gv.litR = nr; gv.dotL = gv.dotR = -1; gv.shape = 0; }
static void gameHint(const char* h) { strlcpy(gv.hint, h, sizeof(gv.hint)); }

// Robot does `cmd` now and, if thenMs > 0, `then` (default: stand up) that much later.
static void robotDo(const char* cmd, unsigned long thenMs = 0, const char* then = "stand") {
  sendCommand(cmd);
  strlcpy(robotLastCmd, cmd, sizeof(robotLastCmd));
  robotSentAt = millis();
  robotSeen = false;
  if (thenMs > 0) { strlcpy(gameThenCmd, then, sizeof(gameThenCmd)); gameThenAt = millis() + thenMs; }
  else gameThenAt = 0;
}

// Robot leans its body (puppet mode) towards pitch / roll degrees for `ms`, then stands up again.
static int leanP = 0, leanR = 0;
static unsigned long leanUntil = 0, leanLastMs = 0;
static void robotLean(int pitch, int roll, unsigned long ms) {
  leanP = pitch; leanR = roll; leanUntil = millis() + ms; leanLastMs = 0;
  strlcpy(robotLastCmd, "puppet", sizeof(robotLastCmd));
  robotSentAt = millis(); robotSeen = false; gameThenAt = 0;
}
// A move by name: the three "lean_..." names use robotLean, everything else is a normal robot command
static void robotPlay(const char* cmd) {
  if (strcmp(cmd, "lean_back") == 0) robotLean(-30, 0, 1300);
  else if (strcmp(cmd, "lean_left") == 0) robotLean(0, -30, 1300);
  else if (strcmp(cmd, "lean_right") == 0) robotLean(0, 30, 1300);
  else robotDo(cmd);
}
static void robotLeanPump(unsigned long now) {
  if (!leanUntil) return;
  if (now >= leanUntil) { leanUntil = 0; sendCommand("stand"); return; }
  if (now - leanLastMs >= 70) {
    leanLastMs = now;
    char pkt[40]; snprintf(pkt, sizeof(pkt), "LEAN %d %d", leanP, leanR);
    sendPacket(pkt);
  }
}

// Has the robot finished the move from the last robotDo()? The robot tells us what it is
// doing 10x per second. typicalMs is used when the robot is off or never reported the move.
static bool robotDone(unsigned long now, unsigned long typicalMs) {
  if (leanUntil) return false;                   // still leaning
  unsigned long t = now - robotSentAt;
  bool linked = robotOnline() && (now - lastReplyMs < 1500);
  if (!linked) return t >= typicalMs;
  if (robotCmd == robotLastCmd) robotSeen = true;
  if (robotSeen) return robotCmd != robotLastCmd || t > typicalMs + 5000;
  return t >= typicalMs;
}

static void gameToMenu() {
  gamePlaying = false;
  gameTurnLight = -1;
  gamePhase = PH_MENU;
  gv.bar = -1.0f;
}

// Leaving GAME mode (or the robot link dropped): stop everything
inline void gameAbort() {
  if (gamePlaying) { spk.stop(); sendCommand("stop"); }
  gameThenAt = 0; leanUntil = 0;
  gameToMenu();
}

inline void gameBegin() {
  gamePrefs.begin("coconut", false);
  saysBest = gamePrefs.getInt("saysBest", 0);
  redBestMs = gamePrefs.getULong("redBest", 0);
  whackBest = gamePrefs.getInt("whackBest", 0);
  tiltBest = gamePrefs.getInt("tiltBest", 0);
  wakeBestMs = gamePrefs.getULong("wakeBest", 0);
  gv.bar = -1.0f;
}

// ---------------------------------------------------------------------------
// 1. QUICK DRAW
// ---------------------------------------------------------------------------
static uint8_t qdScore[2];
static unsigned long qdGoAt = 0, qdFakeAt = 0, qdFlashUntil = 0;
enum { QD_READY, QD_WAIT, QD_DRAW, QD_RESULT, QD_OVER };

static void qdStartRound(unsigned long now) {
  gameSet(QD_READY, now);
  gameText("READY...", ST7735_TFT::COLOR_WHITE, "wait for the BOW", "too early = foul");
}

static void qdUpdate(unsigned long now, bool lE, bool rE) {
  unsigned long t = now - gameT0;
  gameGrids(GC_CYAN, qdScore[0] * 3, GC_PINK, qdScore[1] * 3);
  char buf[18];
  switch (gameState) {
    case QD_READY:
      if (t > 1800) {
        gameSet(QD_WAIT, now);
        qdGoAt = now + random(2500, 7000);
        qdFakeAt = now + random(900, 1800);
        robotDo(random(2) ? "wiggle" : "bounce");            // teasing
        gameText("STEADY", ST7735_TFT::COLOR_YELLOW, "wait for it...", "");
      }
      break;
    case QD_WAIT:
      if (lE || rE) {                                        // pressed before the signal
        int fouler = lE ? 0 : 1;
        qdScore[1 - fouler]++;
        sfx(SFX_NOPE);
        robotDo("shrug", 2200);
        snprintf(buf, sizeof(buf), "%s jumped early", fouler == 0 ? "LEFT" : "RIGHT");
        gameText("TOO SOON", ST7735_TFT::COLOR_RED, buf, "point to the other");
        gameSet(QD_RESULT, now);
      } else if (now >= qdGoAt && robotDone(now, 2500)) {     // never shout DRAW while Coconut is still teasing
        spk.playTone(1568, 260);
        robotDo("bow", 1500);
        gameText("DRAW!", ST7735_TFT::COLOR_GREEN, "PRESS NOW!", "");
        gameSet(QD_DRAW, now);
      } else if (now >= qdFakeAt && qdGoAt - now > 900) {    // fake-out: wrong colour, wrong sound
        spk.playTone(180, 130);
        qdFlashUntil = now + 160;
        qdFakeAt = now + random(700, 1600);
      }
      if (now < qdFlashUntil) gameGrids(GC_YELLOW, 9, GC_YELLOW, 9);
      break;
    case QD_DRAW:
      gameGrids(GC_WHITE, 9, GC_WHITE, 9);
      if (lE || rE) {
        int winner = (lE && rE) ? random(2) : (lE ? 0 : 1);
        qdScore[winner]++;
        sfx(SFX_OK);
        robotDo(winner == 0 ? "wave_left" : "wave_right");
        snprintf(buf, sizeof(buf), "in %lu ms", t);
        gameText(winner == 0 ? "LEFT!" : "RIGHT!", winner == 0 ? rgb565(GC_CYAN) : rgb565(GC_PINK), buf, "");
        gameSet(QD_RESULT, now);
      } else if (t > 3000) {
        gameText("TOO SLOW", ST7735_TFT::COLOR_ORANGE, "nobody pressed", "");
        gameSet(QD_RESULT, now);
      }
      break;
    case QD_RESULT:
      snprintf(gv.l3, sizeof(gv.l3), "LEFT %d : %d RIGHT", qdScore[0], qdScore[1]);
      if (t > 2500 && robotDone(now, 2800)) {                // let Coconut finish waving at the winner
        if (qdScore[0] >= 3 || qdScore[1] >= 3) {
          sfx(SFX_ARRIVED);
          robotDo("dance", 4500);
          snprintf(buf, sizeof(buf), "LEFT %d : %d RIGHT", qdScore[0], qdScore[1]);
          gameText(qdScore[0] >= 3 ? "L WINS!" : "R WINS!", ST7735_TFT::COLOR_GREEN, "champion!", buf);
          gameSet(QD_OVER, now);
        } else qdStartRound(now);
      }
      break;
    case QD_OVER:
      if ((now / 200) % 2) gameGrids(qdScore[0] >= 3 ? GC_CYAN : GC_OFF, 9, qdScore[1] >= 3 ? GC_PINK : GC_OFF, 9);
      if (t > 5000) gameToMenu();
      break;
  }
}

// ---------------------------------------------------------------------------
// 2. COCONUT SAYS
// ---------------------------------------------------------------------------
// Seven moves. What you do on the controller  ->  what Coconut does
enum { SY_LEFT = 0, SY_RIGHT, SY_SHAKE, SY_TILT, SY_BACK, SY_TLEFT, SY_TRIGHT, SY_COUNT };
static const char* const SY_NAMES[SY_COUNT] = {"L BUTTON", "R BUTTON", "SHAKE", "TILT FWD", "TILT BCK", "TILT L", "TILT R"};
static const char* const SY_CMDS[SY_COUNT]  = {"wave_left", "wave_right", "wiggle", "bow", "lean_back", "lean_left", "lean_right"};
static const uint16_t SY_SHOW_MS[SY_COUNT]  = {2500, 2500, 2400, 2000, 1500, 1500, 1500};   // only used when the robot is off
static const float SY_TONES[SY_COUNT]       = {262, 294, 330, 392, 440, 494, 523};
static const CtrlColor SY_COLORS[SY_COUNT]  = {GC_CYAN, GC_PINK, GC_YELLOW, GC_GREEN, GC_RED, GC_WHITE, CtrlColor{255, 120, 0}};
#define SAYS_EASY_MOVES 4                        // the first rounds only use the first 4 moves
static uint8_t saysSeq[40];
static int saysLen = 0, saysIdx = 0;
static bool saysTiltArmed = false;
static unsigned long saysLockUntil = 0, saysTiltSince = 0;
static int saysTiltDir = -1;
enum { SAYS_INTRO, SAYS_SHOW, SAYS_INPUT, SAYS_ECHO, SAYS_GOOD, SAYS_FAIL, SAYS_TURN };
static unsigned long saysWarnUntil = 0;         // "NOT YET!" is on the screen until then

// Shown before every round, so it is clear who goes first
static void saysRoundIntro() {
  char buf[10]; snprintf(buf, sizeof(buf), "ROUND %d", saysLen);
  gameText(buf, ST7735_TFT::COLOR_YELLOW, "1. WATCH Coconut", "2. then COPY it");
  gameTurnLight = 0;
}

static void saysAdd() {
  int kinds = !imuOk ? 2 : (saysLen < 3 ? SAYS_EASY_MOVES : SY_COUNT);   // no orientation sensor: buttons only
  if (saysLen < (int)sizeof(saysSeq)) saysSeq[saysLen++] = random(kinds);
}

// LED picture for a move: a button lights its own side, a tilt lights the edge you tip towards
static void saysLeds(int s, bool on) {
  gameGrids(SY_COLORS[s], 0, SY_COLORS[s], 0);
  if (!on) return;
  switch (s) {
    case SY_LEFT:   gv.litL = 9; break;
    case SY_RIGHT:  gv.litR = 9; break;
    case SY_SHAKE:  gv.litL = gv.litR = 9; break;
    case SY_TILT:   gv.shape = 1; break;
    case SY_BACK:   gv.shape = 2; break;
    case SY_TLEFT:  gv.shape = 3; break;
    case SY_TRIGHT: gv.shape = 4; break;
  }
}

static void saysShowStep(unsigned long now) {
  uint8_t s = saysSeq[saysIdx];
  gameSet(SAYS_SHOW, now);
  spk.playTone(SY_TONES[s], 350);
  robotPlay(SY_CMDS[s]);
  char buf[18]; snprintf(buf, sizeof(buf), "move %d of %d", saysIdx + 1, saysLen);
  gameText("WATCH!", ST7735_TFT::COLOR_YELLOW, "Coconut's turn", buf);   // no move name here: people read it as "press this now"
  gameTurnLight = 0;                                         // dark buttons = hands off
}

// Which move did the player just make? -1 = none
static int saysInput(unsigned long now, bool lE, bool rE) {
  bool shaken = imuOk && imu.wasShaken();      // read every loop so an old shake is not counted later
  float ap = fabsf(tiltPitch), ar = fabsf(tiltRoll);
  if (ap < 12.0f && ar < 12.0f) saysTiltArmed = true;          // must come back to level between tilts
  if (now < saysLockUntil) { saysTiltSince = 0; return -1; }
  int got = -1;
  int dir = -1;                                                // which way is it tipped right now?
  if (imuOk && saysTiltArmed && max(ap, ar) > 28.0f)
    dir = (ap >= ar) ? (tiltPitch > 0 ? SY_TILT : SY_BACK) : (tiltRoll > 0 ? SY_TRIGHT : SY_TLEFT);
  if (lE) got = SY_LEFT;
  else if (rE) got = SY_RIGHT;
  else if (shaken) got = SY_SHAKE;
  else if (dir >= 0) {                                         // must be HELD that way, a shake only swings through
    if (dir != saysTiltDir || saysTiltSince == 0) { saysTiltDir = dir; saysTiltSince = now; }
    if (now - saysTiltSince > 350) { got = dir; saysTiltArmed = false; }
  } else saysTiltSince = 0;
  if (got >= 0) { saysLockUntil = now + (got == SY_SHAKE ? 900 : 350); saysTiltSince = 0; }
  return got;
}

static void saysUpdate(unsigned long now, bool lE, bool rE) {
  unsigned long t = now - gameT0;
  char buf[18];
  int in = saysInput(now, lE, rE);
  switch (gameState) {
    case SAYS_INTRO:
      gameGrids(GC_YELLOW, 9, GC_YELLOW, 9);
      if (t > 2200) { saysIdx = 0; saysShowStep(now); }
      break;
    case SAYS_SHOW: {
      uint8_t s = saysSeq[saysIdx];
      saysLeds(s, (now / 300) % 2);                            // blinks for as long as Coconut is doing the move
      if (in >= 0 && now > saysWarnUntil) { saysWarnUntil = now + 1200; spk.playTone(160, 180); }   // pressed too early: no penalty, just a reminder
      strlcpy(gv.l2, now < saysWarnUntil ? "NOT YET! watch" : "Coconut's turn", sizeof(gv.l2));
      if (t > 900 && robotDone(now, SY_SHOW_MS[s])) {          // go on only when Coconut has finished it
        if (++saysIdx < saysLen) saysShowStep(now);
        else {
          if (s == SY_TILT) sendCommand("stand");
          saysIdx = 0;
          snprintf(buf, sizeof(buf), saysLen == 1 ? "copy the move" : "copy all %d moves", saysLen);
          gameText("YOUR GO!", ST7735_TFT::COLOR_GREEN, buf, "in the same order");
          sfx("go:d=16,o=6,b=220:c,e,g,8c7");
          gameTurnLight = 1;
          gameSet(SAYS_TURN, now);
        }
      }
      break;
    }
    case SAYS_TURN:                                            // hand-over: a clear pause between Coconut's turn and yours
      gameGrids(GC_GREEN, 9, GC_GREEN, 9);
      if (t > 1300) { saysTiltArmed = false; saysLockUntil = now + 200; gameSet(SAYS_INPUT, now); }
      break;
    case SAYS_INPUT:
      snprintf(buf, sizeof(buf), "move %d of %d", saysIdx + 1, saysLen);
      gameText("YOUR GO!", ST7735_TFT::COLOR_WHITE, buf, imuOk ? "buttons shake tilt" : "L or R button");
      gameGrids(GC_WHITE, 1, GC_WHITE, 1);
      gameTurnLight = 1;
      if (in >= 0) {
        if (in == saysSeq[saysIdx]) {
          spk.playTone(SY_TONES[in], 180);
          robotPlay(SY_CMDS[in]);                              // Coconut copies your move
          saysIdx++;
          if (saysIdx < saysLen) snprintf(buf, sizeof(buf), "then move %d of %d", saysIdx + 1, saysLen); else buf[0] = 0;
          gameText("GOOD!", ST7735_TFT::COLOR_GREEN, "wait: it copies", buf);
          gameTurnLight = 0;
          gameSet(SAYS_ECHO, now);
        } else {
          snprintf(buf, sizeof(buf), "it was %s", SY_NAMES[saysSeq[saysIdx]]);
          gameText("OOPS!", ST7735_TFT::COLOR_RED, buf, "");
          gameSet(SAYS_FAIL, now);
        }
      } else if (t > 8000) {
        gameText("TOO SLOW", ST7735_TFT::COLOR_RED, "time ran out", "");
        gameSet(SAYS_FAIL, now);
      }
      if (gameState == SAYS_FAIL) {
        gameTurnLight = -1;
        int score = saysLen - 1;
        if (score > saysBest) { saysBest = score; gamePrefs.putInt("saysBest", saysBest); }
        snprintf(gv.l3, sizeof(gv.l3), "score %d  best %d", score, saysBest);
        sfx("sad:d=8,o=5,b=140:e,d,c,4a4");
        robotDo("dead", 3200);
      }
      break;
    case SAYS_ECHO: {                                          // wait until Coconut has finished copying
      int s = saysSeq[saysIdx - 1];
      saysLeds(s, true);
      if (t > 500 && robotDone(now, SY_SHOW_MS[s])) {
        if (s == SY_TILT) sendCommand("stand");
        saysTiltArmed = false; saysLockUntil = now + 200;
        if (saysIdx >= saysLen) {
          snprintf(buf, sizeof(buf), "%d in a row", saysLen);
          gameText("YES!", ST7735_TFT::COLOR_GREEN, buf, "");
          sfx(SFX_OK);
          gameSet(SAYS_GOOD, now);
        } else { spk.playTone(880, 90); gameSet(SAYS_INPUT, now); }   // beep + white buttons = go on
      }
      break;
    }
    case SAYS_GOOD:
      gameGrids(GC_GREEN, 9, GC_GREEN, 9);
      if (t > 1300) { saysAdd(); saysRoundIntro(); gameSet(SAYS_INTRO, now); }
      break;
    case SAYS_FAIL:
      gameGrids(GC_RED, (now / 250) % 2 ? 9 : 0, GC_RED, (now / 250) % 2 ? 9 : 0);
      if (t > 5000) gameToMenu();
      break;
  }
}

// ---------------------------------------------------------------------------
// 3. RED LIGHT, GREEN LIGHT
// ---------------------------------------------------------------------------
static float redProgress = 0;                    // 0..100
static int redLives = 3, redLastBtn = -1;
static unsigned long redPhaseEnd = 0, redRunStart = 0;
static float redRefPitch = 0, redRefRoll = 0;
static bool redRefTaken = false;
enum { RED_INTRO, RED_GREEN, RED_RED, RED_CAUGHT, RED_WIN, RED_LOSE };
#define RED_TUNE "run:d=8,o=5,b=220:c,e,g,e,c,e,g,e,d,f,a,f,d,f,a,f"

static void redGoGreen(unsigned long now) {
  gameSet(RED_GREEN, now);
  redPhaseEnd = now + random(2200, 5200);
  redLastBtn = -1;
  robotDo("rest");                               // Coconut lies down = not looking
  sfx(RED_TUNE);
}

static void redUpdate(unsigned long now, bool lE, bool rE) {
  unsigned long t = now - gameT0;
  char buf[18];
  gv.bar = redProgress / 100.0f;
  snprintf(buf, sizeof(buf), "lives: %d", redLives);
  switch (gameState) {
    case RED_INTRO:
      gameText("READY?", ST7735_TFT::COLOR_WHITE, "music: tap L R L R", "silence: FREEZE!");
      gameGrids(GC_YELLOW, 9, GC_YELLOW, 9);
      if (t > 2600) { redRunStart = now; redGoGreen(now); }
      break;
    case RED_GREEN:
      gameText("GO GO GO", ST7735_TFT::COLOR_GREEN, "tap L R L R ...", buf);
      gameGrids(GC_GREEN, redLastBtn == 1 ? 9 : 3, GC_GREEN, redLastBtn == 0 ? 9 : 3);   // lights up the side to press next
      if (lE && redLastBtn != 0) { redProgress += 2.5f; redLastBtn = 0; }
      else if (rE && redLastBtn != 1) { redProgress += 2.5f; redLastBtn = 1; }
      if (ATECH_SOUND_ENABLED && !spk.isPlaying()) sfx(RED_TUNE);
      if (redProgress >= 100.0f) {
        unsigned long took = now - redRunStart;
        bool record = (redBestMs == 0 || took < redBestMs);
        if (record) { redBestMs = took; gamePrefs.putULong("redBest", redBestMs); }
        snprintf(buf, sizeof(buf), "time %lu.%lu s", took / 1000, (took % 1000) / 100);
        gameText("YOU WIN!", ST7735_TFT::COLOR_GREEN, buf, record ? "NEW RECORD!" : "");
        sfx(SFX_ARRIVED);
        robotDo("dance", 4500);
        gameSet(RED_WIN, now);
      } else if (now >= redPhaseEnd) {
        spk.stop();
        robotDo("stand");                        // Coconut jumps up = watching you
        redPhaseEnd = now + random(1800, 3600);
        redRefTaken = false;
        gameSet(RED_RED, now);
      }
      break;
    case RED_RED: {
      gameText("FREEZE", ST7735_TFT::COLOR_RED, "don't move!", buf);
      gameGrids(GC_RED, 9, GC_RED, 9);
      if (t < 450) break;                        // time to react
      if (!redRefTaken) { redRefPitch = tiltPitch; redRefRoll = tiltRoll; redRefTaken = true; }
      bool moved = imuOk && (fabsf(tiltPitch - redRefPitch) > 9.0f || fabsf(tiltRoll - redRefRoll) > 9.0f);
      if (lE || rE || moved) {
        redLives--;
        redProgress = max(0.0f, redProgress - 20.0f);
        sfx(SFX_NOPE);
        if (redLives <= 0) {
          gameText("CAUGHT!", ST7735_TFT::COLOR_RED, "no lives left", "");
          robotDo("dead", 3200);
          gameSet(RED_LOSE, now);
        } else {
          gameText("CAUGHT!", ST7735_TFT::COLOR_RED, moved ? "you moved" : "you pressed", "back 20 steps");
          robotDo("shrug", 2000);
          gameSet(RED_CAUGHT, now);
        }
      } else if (now >= redPhaseEnd) redGoGreen(now);
      break;
    }
    case RED_CAUGHT:
      gameGrids(GC_RED, (now / 150) % 2 ? 9 : 0, GC_RED, (now / 150) % 2 ? 9 : 0);
      if (t > 2400) redGoGreen(now);
      break;
    case RED_WIN:
      gameGrids(GC_GREEN, (now / 120) % 10, GC_GREEN, (now / 120) % 10);
      if (t > 5500) gameToMenu();
      break;
    case RED_LOSE:
      gameGrids(GC_RED, 9, GC_RED, 9);
      if (t > 4500) gameToMenu();
      break;
  }
}

// ---------------------------------------------------------------------------
// 4. HOT POTATO
// ---------------------------------------------------------------------------
static unsigned long potBoomAt = 0, potNextTick = 0;
static bool potTick = false;
enum { POT_INTRO, POT_TICK, POT_BOOM };

static void potUpdate(unsigned long now, bool lE, bool rE) {
  (void)lE; (void)rE;
  unsigned long t = now - gameT0;
  switch (gameState) {
    case POT_INTRO:
      gameText("PASS IT!", ST7735_TFT::COLOR_ORANGE, "don't hold it", "when it goes BOOM");
      gameGrids(GC_YELLOW, 9, GC_YELLOW, 9);
      if (t > 2200) {
        potBoomAt = now + random(8000, 24000);
        potNextTick = now;
        robotDo("wiggle");
        gameSet(POT_TICK, now);
      }
      break;
    case POT_TICK:
      if (now >= potBoomAt) {
        spk.playTone(90, 1100);
        robotDo("dead", 3500);
        gameText("BOOM!", ST7735_TFT::COLOR_RED, "you're out!", "");
        gameSet(POT_BOOM, now);
      } else if (now >= potNextTick) {
        unsigned long left = potBoomAt - now;
        potNextTick = now + constrain(left / 22, 110UL, 800UL);      // ticks faster and faster
        potTick = !potTick;
        spk.playTone(potTick ? 1100 : 880, 35);
        gameText(potTick ? "TICK" : "TOCK", ST7735_TFT::COLOR_ORANGE, "pass it on!", "");
      }
      gameGrids(GC_YELLOW, potTick ? 9 : 0, GC_YELLOW, potTick ? 0 : 9);
      break;
    case POT_BOOM:
      gameGrids(GC_RED, (now / 100) % 2 ? 9 : 0, GC_RED, (now / 100) % 2 ? 9 : 0);
      if (t > 5000) gameToMenu();
      break;
  }
}

// ---------------------------------------------------------------------------
// 5. TILT MATCH
// ---------------------------------------------------------------------------
static int tiltTarget = 4, tiltScore = 0;
static unsigned long tiltOnSince = 0, tiltLastLean = 0;
enum { TILT_INTRO, TILT_PLAY, TILT_OVER };
#define GAME_ROUND_MS 30000UL

static int tiltCell() {
  int row = constrain(1 - (int)lroundf(tiltPitch / 15.0f), 0, 2), col = constrain(1 + (int)lroundf(tiltRoll / 15.0f), 0, 2);
  return row * 3 + col;
}

static void tiltUpdate(unsigned long now, bool lE, bool rE) {
  (void)lE; (void)rE;
  unsigned long t = now - gameT0;
  char buf[18];
  if (!imuOk) { gameText("NO TILT", ST7735_TFT::COLOR_RED, "needs the", "orientation sensor"); if (t > 3000) gameToMenu(); return; }
  switch (gameState) {
    case TILT_INTRO:
      gameText("READY?", ST7735_TFT::COLOR_WHITE, "tilt your dot onto", "the target dot");
      gameGrids(GC_YELLOW, 9, GC_YELLOW, 9);
      if (t > 2400) { tiltScore = 0; tiltTarget = random(9); tiltOnSince = 0; gameSet(TILT_PLAY, now); }
      break;
    case TILT_PLAY: {
      int me = tiltCell();
      gameGrids(GC_WHITE, 0, GC_CYAN, 0);
      gv.dotL = tiltTarget; gv.dotR = me;
      if (me == tiltTarget) { gv.colR = GC_GREEN; if (tiltOnSince == 0) tiltOnSince = now; } else tiltOnSince = 0;
      if (tiltOnSince && now - tiltOnSince > 350) {            // held on the target: point!
        tiltScore++;
        spk.playTone(660 + tiltScore * 25, 90);
        int next; do { next = random(9); } while (next == tiltTarget);
        tiltTarget = next; tiltOnSince = 0;
      }
      if (now - tiltLastLean >= 70) {                          // Coconut leans the way you tilt
        tiltLastLean = now;
        char pkt[40]; snprintf(pkt, sizeof(pkt), "LEAN %d %d", (int)lroundf(tiltPitch), (int)lroundf(tiltRoll));
        sendPacket(pkt);
      }
      snprintf(buf, sizeof(buf), "score %d", tiltScore);
      gameText("MATCH!", ST7735_TFT::COLOR_CYAN, buf, "left = target");
      gv.bar = 1.0f - (float)t / GAME_ROUND_MS;
      if (t >= GAME_ROUND_MS) {
        bool record = tiltScore > tiltBest;
        if (record) { tiltBest = tiltScore; gamePrefs.putInt("tiltBest", tiltBest); }
        snprintf(buf, sizeof(buf), "score %d  best %d", tiltScore, tiltBest);
        gameText("TIME!", ST7735_TFT::COLOR_YELLOW, buf, record ? "NEW RECORD!" : "");
        gv.bar = -1.0f;
        sfx(record ? SFX_ARRIVED : SFX_OK);
        robotDo(record ? "dance" : "wiggle");
        gameSet(TILT_OVER, now);
      }
      break;
    }
    case TILT_OVER:
      gameGrids(GC_CYAN, (now / 120) % 10, GC_CYAN, (now / 120) % 10);
      if (t > 5000) gameToMenu();
      break;
  }
}

// ---------------------------------------------------------------------------
// 6. WHACK-A-LIGHT
// ---------------------------------------------------------------------------
static int whackSide = -1, whackScore = 0;       // -1 = no light right now
static unsigned long whackNextAt = 0, whackPenaltyUntil = 0;
enum { WH_INTRO, WH_PLAY, WH_OVER };

static void whackUpdate(unsigned long now, bool lE, bool rE) {
  unsigned long t = now - gameT0;
  char buf[18];
  switch (gameState) {
    case WH_INTRO:
      gameText("READY?", ST7735_TFT::COLOR_WHITE, "press the side", "that lights up");
      gameGrids(GC_YELLOW, 9, GC_YELLOW, 9);
      if (t > 2400) { whackScore = 0; whackSide = -1; whackNextAt = now + 400; robotDo("wiggle"); gameSet(WH_PLAY, now); }
      break;
    case WH_PLAY: {
      bool penalty = now < whackPenaltyUntil;
      if (whackSide < 0 && now >= whackNextAt) whackSide = random(2);
      if (penalty) gameGrids(GC_RED, 9, GC_RED, 9);
      else gameGrids(GC_GREEN, whackSide == 0 ? 9 : 0, GC_GREEN, whackSide == 1 ? 9 : 0);
      if ((lE || rE) && !penalty) {
        int pressed = lE ? 0 : 1;
        if (whackSide == pressed) { whackScore++; spk.playTone(pressed ? 880 : 660, 60); }
        else { whackScore = max(0, whackScore - 1); spk.playTone(160, 200); whackPenaltyUntil = now + 500; }   // wrong side or too early
        whackSide = -1;
        whackNextAt = now + random(150, 600);
      }
      snprintf(buf, sizeof(buf), "score %d", whackScore);
      gameText("WHACK!", ST7735_TFT::COLOR_GREEN, buf, "");
      gv.bar = 1.0f - (float)t / GAME_ROUND_MS;
      if (t >= GAME_ROUND_MS) {
        bool record = whackScore > whackBest;
        if (record) { whackBest = whackScore; gamePrefs.putInt("whackBest", whackBest); }
        snprintf(buf, sizeof(buf), "score %d  best %d", whackScore, whackBest);
        gameText("TIME!", ST7735_TFT::COLOR_YELLOW, buf, record ? "NEW RECORD!" : "");
        gv.bar = -1.0f;
        sfx(record ? SFX_ARRIVED : SFX_OK);
        robotDo(record ? "dance" : "bounce");
        gameSet(WH_OVER, now);
      }
      break;
    }
    case WH_OVER:
      gameGrids(GC_GREEN, (now / 120) % 10, GC_GREEN, (now / 120) % 10);
      if (t > 5000) gameToMenu();
      break;
  }
}

// ---------------------------------------------------------------------------
// 7. WAKE UP!   (uses the controller's microphone)
// ---------------------------------------------------------------------------
static float wakeBar = 0;                        // 0..1
static unsigned long wakeLastMs = 0;
enum { WK_INTRO, WK_PLAY, WK_AWAKE, WK_FAIL };

static void wakeUpdate(unsigned long now, bool lE, bool rE) {
  (void)lE; (void)rE;
  unsigned long t = now - gameT0;
  char buf[18];
  switch (gameState) {
    case WK_INTRO:
      gameText("SHHH...", ST7735_TFT::COLOR_WHITE, "Coconut is asleep", "get ready to SHOUT");
      gameGrids(GC_CYAN, 1, GC_CYAN, 1);
      if (t > 3000) { wakeBar = 0; wakeLastMs = now; gameSet(WK_PLAY, now); }
      break;
    case WK_PLAY: {
      float dt = (now - wakeLastMs) / 1000.0f; wakeLastMs = now;
      float loud = constrain((voiceLevelDb() + 30.0f) / 18.0f, 0.0f, 1.0f);     // normal talking ~0, shouting ~1
      wakeBar = constrain(wakeBar + dt * (loud * 0.45f - 0.07f), 0.0f, 1.0f);   // about 3 s of real noise fills it
      gv.bar = wakeBar;
      int lit = (int)(wakeBar * 9.0f + 0.5f);
      gameGrids(GC_YELLOW, lit, GC_YELLOW, lit);
      snprintf(buf, sizeof(buf), "%lu.%lu s", t / 1000, (t % 1000) / 100);
      gameText("LOUDER!", ST7735_TFT::COLOR_ORANGE, "shout and clap!", buf);
      if (wakeBar >= 1.0f) {
        bool record = (wakeBestMs == 0 || t < wakeBestMs);
        if (record) { wakeBestMs = t; gamePrefs.putULong("wakeBest", wakeBestMs); }
        snprintf(buf, sizeof(buf), "in %lu.%lu s", t / 1000, (t % 1000) / 100);
        gameText("AWAKE!", ST7735_TFT::COLOR_GREEN, buf, record ? "NEW RECORD!" : "");
        gv.bar = -1.0f;
        robotDo("dance");
        sfx(SFX_ARRIVED);
        gameSet(WK_AWAKE, now);
      } else if (t > 30000) {
        gameText("ZZZ...", ST7735_TFT::COLOR_CYAN, "too quiet!", "Coconut sleeps on");
        gv.bar = -1.0f;
        gameSet(WK_FAIL, now);
      }
      break;
    }
    case WK_AWAKE:
      gameGrids(GC_GREEN, (now / 120) % 10, GC_GREEN, (now / 120) % 10);
      if (t > 5500) gameToMenu();
      break;
    case WK_FAIL:
      gameGrids(GC_CYAN, 1, GC_CYAN, 1);
      if (t > 4000) { sendCommand("stand"); gameToMenu(); }
      break;
  }
}

// ---------------------------------------------------------------------------
// 8. DON'T WAKE COCONUT   (the opposite of WAKE UP!: uses the microphone too)
// ---------------------------------------------------------------------------
static float sneakWake = 0, sneakProgress = 0, sneakBaseDb = -50.0f, sneakBaseSum = 0;
static int sneakBaseN = 0, sneakLastBtn = -1;
static unsigned long sneakLastMs = 0;
enum { SN_INTRO, SN_PLAY, SN_WIN, SN_LOSE };

static void sneakUpdate(unsigned long now, bool lE, bool rE) {
  unsigned long t = now - gameT0;
  switch (gameState) {
    case SN_INTRO:                                             // measures how noisy the room already is
      gameText("SHHH...", ST7735_TFT::COLOR_CYAN, "Coconut is asleep", "listening to room");
      gameGrids(GC_CYAN, 1, GC_CYAN, 1);
      if (t > 1200) { sneakBaseSum += voiceLevelDb(); sneakBaseN++; }
      if (t > 3800) {
        sneakBaseDb = sneakBaseN ? sneakBaseSum / sneakBaseN : -50.0f;
        sneakWake = 0; sneakProgress = 0; sneakLastBtn = -1; sneakLastMs = now;
        gameSet(SN_PLAY, now);
      }
      break;
    case SN_PLAY: {
      float dt = (now - sneakLastMs) / 1000.0f; sneakLastMs = now;
      float loud = constrain((voiceLevelDb() - sneakBaseDb - 8.0f) / 14.0f, 0.0f, 1.0f);   // louder than the room = noise
      sneakWake = constrain(sneakWake + dt * (loud * 0.7f - 0.06f), 0.0f, 1.0f);
      if (lE && sneakLastBtn != 0) { sneakProgress += 2.0f; sneakLastBtn = 0; }
      else if (rE && sneakLastBtn != 1) { sneakProgress += 2.0f; sneakLastBtn = 1; }
      gv.bar = sneakProgress / 100.0f;
      int lit = (int)(sneakWake * 9.0f + 0.5f);                // red lights = how close Coconut is to waking
      gameGrids(GC_RED, lit, GC_RED, lit);
      gameText("SNEAK...", ST7735_TFT::COLOR_CYAN, "tap L R quietly", lit >= 5 ? "IT IS STIRRING!" : "red = waking up");
      if (sneakWake >= 1.0f) {
        gameText("AWAKE!", ST7735_TFT::COLOR_RED, "too loud!", "Coconut is angry");
        gv.bar = -1.0f;
        spk.playTone(140, 700);
        robotDo("boxing", 3000);
        gameSet(SN_LOSE, now);
      } else if (sneakProgress >= 100.0f) {
        char buf[18]; snprintf(buf, sizeof(buf), "in %lu.%lu s", t / 1000, (t % 1000) / 100);
        gameText("SAFE!", ST7735_TFT::COLOR_GREEN, "you sneaked past", buf);
        gv.bar = -1.0f;
        sfx(SFX_OK);
        gameSet(SN_WIN, now);
      }
      break;
    }
    case SN_WIN:
      gameGrids(GC_GREEN, (now / 150) % 10, GC_GREEN, (now / 150) % 10);
      if (t > 4500) { sendCommand("stand"); gameToMenu(); }
      break;
    case SN_LOSE:
      gameGrids(GC_RED, (now / 120) % 2 ? 9 : 0, GC_RED, (now / 120) % 2 ? 9 : 0);
      if (t > 5000) gameToMenu();
      break;
  }
}

// ---------------------------------------------------------------------------
// Guides: a few screens per game. Some ask you to DO the move before going on.
// ---------------------------------------------------------------------------
#define GUIDE_NEXT (-1)                           // just press RIGHT to continue
struct GuidePage { const char* big; const char* l2; const char* l3; int8_t expect; const char* robot; };

static const GuidePage GUIDE_QD[] = {
  {"2 PLAYER", "each player gets", "one button", GUIDE_NEXT, nullptr},
  {"LEFT", "left player:", "press YOUR button", SY_LEFT, "wave_left"},
  {"RIGHT", "right player:", "press YOUR button", SY_RIGHT, "wave_right"},
  {"WAIT...", "Coconut BOWS and", "screen says DRAW!", GUIDE_NEXT, "bow"},
  {"THEN GO", "first press wins", "Coconut waves at you", GUIDE_NEXT, nullptr},
  {"CAREFUL", "yellow flash = FAKE", "early press = foul", GUIDE_NEXT, nullptr},
};
static const GuidePage GUIDE_SAYS[] = {
  {"COPY ME", "Coconut does moves", "you repeat them", GUIDE_NEXT, nullptr},
  {"LEFT", "Coconut waves LEFT", "press LEFT button", SY_LEFT, "wave_left"},
  {"RIGHT", "Coconut waves RIGHT", "press RIGHT button", SY_RIGHT, "wave_right"},
  {"SHAKE", "Coconut wiggles", "SHAKE the remote", SY_SHAKE, "wiggle"},
  {"TILT FWD", "Coconut bows: tip", "remote away + hold", SY_TILT, "bow"},
  {"TILT BCK", "Coconut leans back", "tip remote to you", SY_BACK, "lean_back"},
  {"TILT L", "Coconut leans left", "tip remote left", SY_TLEFT, "lean_left"},
  {"TILT R", "Coconut leans right", "tip remote right", SY_TRIGHT, "lean_right"},
  {"READY!", "watch all moves", "then copy in order", GUIDE_NEXT, nullptr},
};
static const GuidePage GUIDE_RED[] = {
  {"MUSIC ON", "Coconut sleeps:", "you can run", GUIDE_NEXT, "rest"},
  {"RUN", "tap LEFT...", "", SY_LEFT, nullptr},
  {"RUN", "...then RIGHT", "keep swapping L R", SY_RIGHT, nullptr},
  {"SILENCE", "Coconut stands up", "and watches you", GUIDE_NEXT, "stand"},
  {"FREEZE", "no pressing and", "hold remote still", GUIDE_NEXT, nullptr},
  {"GOAL", "fill the bar", "you have 3 lives", GUIDE_NEXT, nullptr},
};
static const GuidePage GUIDE_POT[] = {
  {"PASS IT", "hand the remote", "to the next player", GUIDE_NEXT, nullptr},
  {"TICK...", "it ticks faster", "and faster", GUIDE_NEXT, nullptr},
  {"BOOM!", "holding it at the", "BOOM = you are out", GUIDE_NEXT, nullptr},
};
static const GuidePage GUIDE_TILT[] = {
  {"2 DOTS", "LEFT lights: target", "RIGHT lights: you", GUIDE_NEXT, nullptr},
  {"TILT", "tip the remote to", "move your dot", GUIDE_NEXT, nullptr},
  {"MATCH", "hold on the target", "to score. 30 sec", GUIDE_NEXT, nullptr},
};
static const GuidePage GUIDE_WHACK[] = {
  {"LIGHTS", "one side lights up", "green", GUIDE_NEXT, nullptr},
  {"LEFT", "left lights:", "press LEFT", SY_LEFT, nullptr},
  {"RIGHT", "right lights:", "press RIGHT", SY_RIGHT, nullptr},
  {"FAST!", "wrong side = -1", "30 seconds", GUIDE_NEXT, nullptr},
};
static const GuidePage GUIDE_WAKE[] = {
  {"ASLEEP", "Coconut is", "sleeping", GUIDE_NEXT, "rest"},
  {"SHOUT", "shout and clap at", "the remote's mic", GUIDE_NEXT, nullptr},
  {"WAKE UP", "fill the bar to", "wake Coconut up", GUIDE_NEXT, "stand"},
};
static const GuidePage GUIDE_SNEAK[] = {
  {"ASLEEP", "Coconut sleeps and", "the mic listens", GUIDE_NEXT, "rest"},
  {"SNEAK", "tap LEFT...", "", SY_LEFT, nullptr},
  {"SNEAK", "...then RIGHT", "to fill the bar", SY_RIGHT, nullptr},
  {"QUIET!", "noise = red lights", "all red = it wakes", GUIDE_NEXT, nullptr},
};
#define GUIDE_OF(a) a, (uint8_t)(sizeof(a) / sizeof(a[0]))
static const struct { const GuidePage* pages; uint8_t count; } GUIDES[GAME_COUNT] = {
  {GUIDE_OF(GUIDE_QD)}, {GUIDE_OF(GUIDE_SAYS)}, {GUIDE_OF(GUIDE_RED)}, {GUIDE_OF(GUIDE_POT)},
  {GUIDE_OF(GUIDE_TILT)}, {GUIDE_OF(GUIDE_WHACK)}, {GUIDE_OF(GUIDE_WAKE)}, {GUIDE_OF(GUIDE_SNEAK)},
};

static void gameStartPlay(unsigned long now) {
  gamePhase = PH_PLAY;
  gv.bar = -1.0f;
  gameHint("");
  sfx(SFX_OK);
  gameSet(0, now);
  switch (gameSel) {
    case GAME_QUICKDRAW: qdScore[0] = qdScore[1] = 0; qdStartRound(now); break;
    case GAME_SAYS:      saysLen = 0; saysAdd(); saysRoundIntro(); break;
    case GAME_REDLIGHT:  redProgress = 0; redLives = 3; break;
    case GAME_WAKE:      robotDo("rest"); break;          // Coconut lies down to sleep
    case GAME_SNEAK:     robotDo("rest"); sneakBaseSum = 0; sneakBaseN = 0; break;
    default: break;
  }
}

static void guideUpdate(unsigned long now, bool lE, bool rE) {
  const GuidePage& pg = GUIDES[gameSel].pages[guidePage];
  bool blink = (now / 300) % 2;
  if (!guidePageSent) {                          // new page: Coconut shows the move it belongs to
    guidePageSent = true;
    if (pg.robot) robotPlay(pg.robot);
  }
  int in = saysInput(now, lE, rE);
  bool practice = pg.expect != GUIDE_NEXT && (imuOk || pg.expect <= SY_RIGHT);
  gameText(pg.big, practice ? ST7735_TFT::COLOR_GREEN : ST7735_TFT::COLOR_YELLOW, pg.l2, pg.l3);
  gameHint(practice ? "try it now!" : "R: next");
  if (practice) saysLeds(pg.expect, blink || pg.expect >= SY_TILT);   // same light picture as in the game
  else gameGrids(GC_OFF, 0, GC_YELLOW, blink ? 3 : 1);
  bool next = practice ? (in == pg.expect) : rE;
  if (practice && in >= 0 && in != pg.expect) spk.playTone(160, 150);       // not that one, try again
  if (!next) return;
  if (practice) spk.playTone(SY_TONES[pg.expect], 180); else sfx(SFX_TAP);
  guidePageSent = false;
  if (++guidePage >= GUIDES[gameSel].count) { sendCommand("stand"); gameStartPlay(now); }
}

// ---------------------------------------------------------------------------
// Menu + dispatch.  l / r = buttons held right now.
// ---------------------------------------------------------------------------
inline void gameUpdate(unsigned long now, bool l, bool r) {
  static bool prevL = false, prevR = false;
  bool lE = l && !prevL, rE = r && !prevR;          // "just pressed" (instant, no double-tap wait)
  prevL = l; prevR = r;

  if (gameThenAt && now >= gameThenAt) { gameThenAt = 0; sendCommand(gameThenCmd); }
  robotLeanPump(now);

  if (gamePhase == PH_MENU) {
    if (lE) { gameSel = (gameSel + 1) % GAME_COUNT; sfx(SFX_TAP); }
    char buf[10]; snprintf(buf, sizeof(buf), "GAME %d/%d", gameSel + 1, (int)GAME_COUNT);
    gameText(buf, ST7735_TFT::COLOR_YELLOW, GAME_NAMES[gameSel], GAME_HINTS[gameSel]);
    gameHint("L: next R: choose");
    gv.bar = -1.0f;
    int k = (now / 180) % 9;
    gameGrids(GC_YELLOW, k + 1, GC_YELLOW, 9 - k);
    if (rE) { gamePlaying = true; gamePhase = PH_ASK; sfx(SFX_TAP); }
    return;
  }
  if (gamePhase == PH_ASK) {                         // first time? take the guide. Know it? just play.
    bool blink = (now / 350) % 2;
    gameText("HOW TO?", ST7735_TFT::COLOR_WHITE, "L = show me how", "R = just play");
    gameHint(GAME_NAMES[gameSel]);
    gameGrids(GC_CYAN, blink ? 9 : 3, GC_GREEN, blink ? 3 : 9);
    if (lE) { gamePhase = PH_GUIDE; guidePage = 0; guidePageSent = false; saysLockUntil = now + 300; sfx(SFX_TAP); }
    else if (rE) gameStartPlay(now);
    return;
  }
  if (gamePhase == PH_GUIDE) { guideUpdate(now, lE, rE); return; }

  switch (gameSel) {
    case GAME_QUICKDRAW: qdUpdate(now, lE, rE); break;
    case GAME_SAYS:      saysUpdate(now, lE, rE); break;
    case GAME_REDLIGHT:  redUpdate(now, lE, rE); break;
    case GAME_POTATO:    potUpdate(now, lE, rE); break;
    case GAME_TILT:      tiltUpdate(now, lE, rE); break;
    case GAME_WHACK:     whackUpdate(now, lE, rE); break;
    case GAME_WAKE:      wakeUpdate(now, lE, rE); break;
    case GAME_SNEAK:     sneakUpdate(now, lE, rE); break;
  }
}

inline void gameDraw(ST7735_TFT& t) {
  t.displayText(gv.big, 4, 5, 2, gv.bigColor);
  t.displayText(gv.l2, 4, 28, 1, ST7735_TFT::COLOR_WHITE);
  t.displayText(gv.l3, 4, 41, 1, rgb565(160, 160, 160));
  if (gv.bar >= 0.0f) {
    t.drawRect(3, 56, 98, 10, rgb565(90, 90, 90));
    t.fillRect(4, 57, (int)(96 * constrain(gv.bar, 0.0f, 1.0f)), 8, ST7735_TFT::COLOR_GREEN);
  } else if (gamePhase != PH_PLAY && gv.hint[0]) {
    t.displayText(gv.hint, 2, 68, 1, rgb565(130, 130, 130));
  }
}

inline void gameLeds(NeoPixelGrid& gl, NeoPixelGrid& gr) {
  gl.clear(); gr.clear();
  if (gv.shape) {
    NeoPixelGrid* both[2] = {&gl, &gr};
    for (NeoPixelGrid* g : both) {
      if (gv.shape == 1) g->setRow(0, gv.colL.r, gv.colL.g, gv.colL.b);
      else if (gv.shape == 2) g->setRow(2, gv.colL.r, gv.colL.g, gv.colL.b);
      else if (gv.shape == 3) g->setColumn(0, gv.colL.r, gv.colL.g, gv.colL.b);
      else g->setColumn(2, gv.colL.r, gv.colL.g, gv.colL.b);
    }
    return;
  }
  if (gv.dotL >= 0) gl.setPixelXY(gv.dotL / 3, gv.dotL % 3, gv.colL.r, gv.colL.g, gv.colL.b);
  else for (int i = 0; i < gv.litL && i < 9; i++) gl.setPixel(i, gv.colL.r, gv.colL.g, gv.colL.b);
  if (gv.dotR >= 0) gr.setPixelXY(gv.dotR / 3, gv.dotR % 3, gv.colR.r, gv.colR.g, gv.colR.b);
  else for (int i = 0; i < gv.litR && i < 9; i++) gr.setPixel(i, gv.colR.r, gv.colR.g, gv.colR.b);
}

#endif // COCONUT_REMOTE_GAMES_H

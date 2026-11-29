#ifndef COCONUT_REMOTE_SHOUT_H
#define COCONUT_REMOTE_SHOUT_H

// ============================================================================
// --- SHOUT MODE: DRIVE THE ROBOT WITH YOUR VOICE ---
// ============================================================================
//   RIGHT tap = start / stop listening        LEFT tap = stop the robot
//
//   1. It first listens to the room for a second (so only sound LOUDER than the
//      room counts).
//   2. Hum or sing ONE steady note. That note becomes "straight ahead".
//   3. Now any sound makes Coconut walk:  louder = faster.
//      Sing LOWER than your note = turn left, HIGHER = turn right.
//      A shout or a clap has no clear note, so it just goes straight.
//      Silence = stop.
//
// How the turning works: the microphone task measures the note of your voice
// (voice.h, voicePitch). Here it is compared with your first note, in semitones.
// The speed is sent as "DRIVE <gait> <percent>" (needs the robot firmware from
// 2026-11-16; an older robot ignores the number and walks at normal speed).
// ============================================================================

#define SHOUT_LOUD_START 0.18f     // 0..1 loudness needed to move
#define SHOUT_TURN_SEMITONES 2.5f  // this far below / above your note = turn
#define SHOUT_MIN_SPEED 50         // percent of normal walking speed at a whisper
#define SHOUT_MAX_SPEED 150        // ... and at full volume

static uint8_t shoutPhase = 0;     // 0 off, 1 measuring the room, 2 waiting for your note, 3 driving
static unsigned long shoutT0 = 0, shoutLastSend = 0, shoutQuietSince = 0, shoutNoteAt = 0;
static float shoutBaseSum = 0, shoutBaseDb = -50, shoutCenterHz = 0, shoutLoud = 0, shoutSemi = 0, shoutHzSum = 0;
static int shoutBaseN = 0, shoutHzN = 0, shoutTurn = 0;
static uint32_t shoutSeq = 0;
static const char* shoutDir = "";

inline void shoutAbort() {
  if (shoutDir[0]) sendCommand("stop");
  shoutDir = ""; shoutPhase = 0; shoutLoud = 0;
  voicePitchEnable(false);
}

inline void shoutUpdate(unsigned long now, AtechGesture gl, AtechGesture gr) {
  if (gr == GESTURE_TAP) {
    if (shoutPhase) { shoutAbort(); sfx(SFX_NOPE); }
    else { sfx(SFX_BEEP); shoutPhase = 1; shoutT0 = now; shoutBaseSum = 0; shoutBaseN = 0; shoutHzSum = 0; shoutHzN = 0; shoutTurn = 0; shoutSemi = 0; voicePitchEnable(true); }
  }
  if (gl == GESTURE_TAP || gl == GESTURE_LONG_PRESS) { shoutAbort(); sendCommand("stop"); sfx(SFX_NOPE); }
  if (!shoutPhase) return;
  if (spk.isPlaying()) { shoutT0 = now; return; }          // our own beep must not be measured

  float db = voiceLevelDb();
  if (shoutPhase == 1) {                                   // how loud is the room?
    if (now - shoutT0 > 150) { shoutBaseSum += db; shoutBaseN++; }
    if (now - shoutT0 > 1000 && shoutBaseN > 0) { shoutBaseDb = shoutBaseSum / shoutBaseN; shoutPhase = 2; }
    return;
  }
  shoutLoud += 0.3f * (constrain((db - shoutBaseDb - 9.0f) / 18.0f, 0.0f, 1.0f) - shoutLoud);

  bool fresh = voicePitchSeq() != shoutSeq;                // a new note measurement arrives about 30x per second
  shoutSeq = voicePitchSeq();
  float hz = voicePitchHz();
  if (shoutPhase == 2) {                                   // your first steady note = straight ahead
    if (!fresh) return;
    if (hz > 0 && shoutLoud > 0.12f) { shoutHzSum += hz; if (++shoutHzN >= 10) { shoutCenterHz = shoutHzSum / shoutHzN; shoutPhase = 3; shoutQuietSince = now; } }
    else { shoutHzSum = 0; shoutHzN = 0; }
    return;
  }

  if (fresh && hz > 0) { shoutSemi += 0.45f * (12.0f * log2f(hz / shoutCenterHz) - shoutSemi); shoutNoteAt = now; }
  bool hasNote = now - shoutNoteAt < 250;
  if (!hasNote) shoutTurn = 0;                             // a shout or clap: straight ahead
  else if (shoutSemi < -SHOUT_TURN_SEMITONES) shoutTurn = -1;
  else if (shoutSemi > SHOUT_TURN_SEMITONES) shoutTurn = 1;
  else if (fabsf(shoutSemi) < SHOUT_TURN_SEMITONES - 1.0f) shoutTurn = 0;

  const char* dir = "";
  if (shoutLoud > SHOUT_LOUD_START) { shoutQuietSince = 0; dir = shoutTurn < 0 ? "spin_left" : shoutTurn > 0 ? "spin_right" : "cpg_trot"; }
  else { if (shoutQuietSince == 0) shoutQuietSince = now; if (now - shoutQuietSince < 300) dir = shoutDir; }   // a short breath does not stop it

  if (dir[0] && now - shoutLastSend >= 80) {
    shoutLastSend = now;
    char buf[40];
    snprintf(buf, sizeof(buf), "DRIVE %s %d", dir, SHOUT_MIN_SPEED + (int)(shoutLoud * (SHOUT_MAX_SPEED - SHOUT_MIN_SPEED)));
    sendPacket(buf);
  } else if (!dir[0] && shoutDir[0]) {
    sendCommand("stop");
  }
  shoutDir = dir;
}

inline void shoutDraw(ST7735_TFT& t) {
  const uint16_t orange = rgb565(255, 120, 0), grey = rgb565(160, 160, 160);
  if (shoutPhase == 0) {
    t.displayText("SHOUT", 4, 5, 2, orange);
    t.displayText("voice drives it", 4, 28, 1, ST7735_TFT::COLOR_WHITE);
    t.displayText("R tap: start", 4, 41, 1, ST7735_TFT::COLOR_YELLOW);
    t.displayText("L tap: stop", 4, 54, 1, grey);
  } else if (shoutPhase == 1) {
    t.displayText("SHHH...", 4, 5, 2, ST7735_TFT::COLOR_WHITE);
    t.displayText("listening to", 4, 28, 1, grey);
    t.displayText("the room", 4, 41, 1, grey);
  } else if (shoutPhase == 2) {
    t.displayText("HUM!", 4, 5, 2, ST7735_TFT::COLOR_YELLOW);
    t.displayText("one steady note", 4, 28, 1, ST7735_TFT::COLOR_WHITE);
    t.displayText("= straight ahead", 4, 41, 1, grey);
  } else {
    const char* big = !shoutDir[0] ? "..." : !strcmp(shoutDir, "spin_left") ? "LEFT" : !strcmp(shoutDir, "spin_right") ? "RIGHT" : "GO!";
    t.displayText(big, 4, 5, 2, shoutDir[0] ? ST7735_TFT::COLOR_GREEN : grey);
    t.displayText("low  <note>  high", 1, 26, 1, grey);                 // where your voice is, compared with your note
    t.drawRect(3, 37, 98, 8, rgb565(80, 80, 80));
    t.fillRect(51, 36, 2, 10, rgb565(120, 120, 120));
    int x = constrain(52 + (int)(shoutSemi * 8.0f), 5, 97);
    t.fillRect(x - 2, 38, 5, 6, shoutTurn ? ST7735_TFT::COLOR_YELLOW : ST7735_TFT::COLOR_WHITE);
    t.displayText("louder = faster", 4, 49, 1, grey);
    t.drawRect(3, 60, 98, 9, rgb565(80, 80, 80));
    t.fillRect(4, 61, (int)(96 * constrain(shoutLoud, 0.0f, 1.0f)), 7, shoutLoud > SHOUT_LOUD_START ? orange : rgb565(90, 60, 0));
  }
}

// Left grid lit = going left or straight, right grid lit = going right or straight; more LEDs = louder
inline void shoutLeds(NeoPixelGrid& gl, NeoPixelGrid& gr, unsigned long now) {
  gl.clear(); gr.clear();
  if (shoutPhase == 0) { gl.setPixelXY(1, 1, 80, 35, 0); gr.setPixelXY(1, 1, 80, 35, 0); return; }
  if (shoutPhase == 1) { if ((now / 200) % 2) { gl.setPixelXY(1, 1, 255, 255, 255); gr.setPixelXY(1, 1, 255, 255, 255); } return; }
  if (shoutPhase == 2) { if ((now / 300) % 2) { gl.setAll(255, 200, 0); gr.setAll(255, 200, 0); } return; }
  int lit = constrain((int)(shoutLoud * 9.5f), 1, 9);
  for (int i = 0; i < lit; i++) {
    if (shoutTurn <= 0) gl.setPixelXY(2 - i / 3, i % 3, 255, 120, 0);
    if (shoutTurn >= 0) gr.setPixelXY(2 - i / 3, i % 3, 255, 120, 0);
  }
}

#endif // COCONUT_REMOTE_SHOUT_H

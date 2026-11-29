#ifndef COCONUT_REMOTE_GUIDE_H
#define COCONUT_REMOTE_GUIDE_H

// ============================================================================
// --- GUIDE MODE: THE INSTRUCTIONS, ON THE CONTROLLER ITSELF ---
// ============================================================================
// HOLD BOTH buttons for a second (from any mode) to open it.
// RIGHT tap = next page, LEFT tap = page back, BOTH buttons = leave.
// The last page ("TRY ME") shows every part working live.
//
// To change a page, edit the text below. A line fits 26 letters, a title 13.
// ============================================================================

struct HelpPage { const char* title; CtrlColor color; const char* l[5]; };

static const HelpPage HELP_PAGES[] = {
  {"HELLO!",  {255, 255, 255}, {"This remote drives Coconut", "the robot.", "RIGHT tap = next page", "LEFT tap  = page back", "BOTH buttons = leave"}},
  {"MODES",   {255, 255, 255}, {"BOTH buttons = next mode.", "The LEFT button light and", "the top-right label show", "the mode you are in.", "HOLD both = this guide"}},
  {"PARTS",   {255, 255, 255}, {"2 light grids = robot eyes", "RIGHT button light: green", "= robot found, red = not.", "Screen = the robot's face.", "Inside: tilt, mic, speaker"}},
  {"PET 1/2", {0, 200, 255},   {"LEFT tap : wave left leg", "RIGHT tap: wave right leg", "LEFT 2x  : party", "RIGHT 2x : come to me", "LEFT 3x  : beat dance"}},
  {"PET 2/2", {0, 200, 255},   {"RIGHT 3x  : rhythm echo", "LEFT hold : STOP", "RIGHT hold: alive on/off", "Shake     : happy wiggle", "Face down : robot sleeps"}},
  {"DRIVE",   {0, 255, 120},   {"HOLD a button = walk.", "While you hold, tilt:", "  left / right = turn", "  towards you  = reverse", "Let go = stop"}},
  {"PUPPET",  {255, 60, 200},  {"HOLD a button and tilt:", "the robot leans the same", "way as the remote.", "The speaker sings along.", ""}},
  {"GAME",    {255, 220, 0},   {"LEFT tap  = next game", "RIGHT tap = pick it", "Then LEFT = show me how,", "RIGHT = just play.", "8 games with the robot"}},
  {"ARCADE",  {150, 80, 255},  {"Games on the laptop.", "Open arcade/index.html", "in Chrome and connect.", "This mode then starts", "by itself."}},
  {"SHOUT",   {255, 120, 0},   {"RIGHT tap = start / stop", "Hum one note, then:", "any sound = walk,", "louder = faster,", "low = left, high = right"}},
  {"TRY ME",  {255, 255, 255}, {"", "", "", "", ""}},      // live page, drawn in guideDraw()
};
static const int HELP_COUNT = sizeof(HELP_PAGES) / sizeof(HELP_PAGES[0]);
static int helpPage = 0;
static bool helpL = false, helpR = false, helpShake = false;
static unsigned long helpShakeAt = 0;

inline void guideOpen() { helpPage = 0; }

inline void guideUpdate(unsigned long now, bool l, bool r, AtechGesture gl, AtechGesture gr) {
  helpL = l; helpR = r;
  if (imuOk && imu.wasShaken()) helpShakeAt = now;
  helpShake = helpShakeAt != 0 && now - helpShakeAt < 600;
  if (gr == GESTURE_TAP) { helpPage = (helpPage + 1) % HELP_COUNT; sfx(SFX_TAP); }
  else if (gl == GESTURE_TAP) { helpPage = (helpPage + HELP_COUNT - 1) % HELP_COUNT; sfx(SFX_TAP); }
}

inline void guideDraw(ST7735_TFT& t) {
  const HelpPage& p = HELP_PAGES[helpPage];
  const uint16_t grey = rgb565(150, 150, 150);
  t.displayText(p.title, 2, 1, 2, rgb565(p.color));
  char foot[12]; snprintf(foot, sizeof(foot), "%d/%d", helpPage + 1, HELP_COUNT);
  t.displayText(foot, 124, 5, 1, grey);
  if (helpPage < HELP_COUNT - 1) {
    for (int i = 0; i < 5; i++) t.displayText(p.l[i], 2, 20 + i * 10, 1, ST7735_TFT::COLOR_WHITE);
  } else {                                                   // TRY ME: every part, live
    t.displayText("Press, tilt, shake, talk:", 2, 20, 1, grey);
    t.displayText("LEFT", 2, 33, 1, helpL ? ST7735_TFT::COLOR_GREEN : grey);
    t.fillCircle(34, 36, 4, helpL ? ST7735_TFT::COLOR_GREEN : rgb565(60, 60, 60));
    t.displayText("RIGHT", 50, 33, 1, helpR ? ST7735_TFT::COLOR_GREEN : grey);
    t.fillCircle(88, 36, 4, helpR ? ST7735_TFT::COLOR_GREEN : rgb565(60, 60, 60));
    t.displayText("SHAKE", 106, 33, 1, helpShake ? ST7735_TFT::COLOR_YELLOW : grey);
    char tl[28]; snprintf(tl, sizeof(tl), imuOk ? "tilt: fwd %+03d  side %+03d" : "tilt sensor not found", (int)tiltPitch, (int)tiltRoll);
    t.displayText(tl, 2, 46, 1, ST7735_TFT::COLOR_WHITE);
    t.displayText("mic", 2, 59, 1, grey);
    t.drawRect(24, 58, 132, 9, rgb565(80, 80, 80));
    t.fillRect(25, 59, constrain((int)((voiceLevelDb() + 60.0f) * 2.4f), 0, 130), 7, rgb565(0, 150, 200));
  }
  t.displayText("< LEFT", 2, 71, 1, grey);
  t.displayText("RIGHT >", 116, 71, 1, grey);
}

// A grid lights up while its button is down; otherwise one dot follows the tilt
inline void guideLeds(NeoPixelGrid& gl, NeoPixelGrid& gr) {
  gl.clear(); gr.clear();
  CtrlColor c = HELP_PAGES[helpPage].color;
  int row = constrain(1 - (int)lroundf(tiltPitch / 15.0f), 0, 2), col = constrain(1 + (int)lroundf(tiltRoll / 15.0f), 0, 2);
  if (helpL) gl.setAll(c.r, c.g, c.b); else gl.setPixelXY(row, col, c.r, c.g, c.b);
  if (helpR) gr.setAll(c.r, c.g, c.b); else gr.setPixelXY(row, col, c.r, c.g, c.b);
  if (helpShake) { gl.setAll(255, 200, 0); gr.setAll(255, 200, 0); }
}

#endif // COCONUT_REMOTE_GUIDE_H

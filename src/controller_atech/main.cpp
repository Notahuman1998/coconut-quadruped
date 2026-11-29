// ============================================================================
// --- COCONUT REMOTE on the ATECH 14-PORT ESP32-S3 BOARD ---
// ============================================================================
// Build / upload:   pio run -e controller_atech -t upload
// Pins: config.h section 10.   Drivers: lib/atech_drivers (from the Atech SDK).
//
// On boot it joins the robot's Wi-Fi by itself and keeps re-joining.
// The display shows the robot's emotion; the two LED grids are its "eyes".
//
// MODES - press BOTH buttons together to switch (VOICE only if ATECH_VOICE_MODE_ENABLED = 1):
//
//  1. PET (cyan)      left tap    -> robot waves its LEFT leg
//                     right tap   -> robot waves its RIGHT leg
//                     left double -> Coconut Party      right double -> Come Here (again = cancel)
//                     left triple -> Beat Dance         right triple -> Rhythm Echo
//                     left hold   -> STOP               right hold   -> Alive mode on/off
//                     shake the controller -> happy wiggle
//                     lay it face-down -> robot lies down;  face-up again -> stands up
//
//  In DRIVE and PUPPET a quick tap still waves: left tap = left leg, right tap = right leg.
//
//  2. DRIVE (green)   HOLD a button = robot walks FORWARD. While holding, tilt the
//                     controller left / right to turn, tilt it back to reverse.
//                     Let go = robot stops (dead-man switch).
//                     The screen shows the tilt numbers and what is being sent.
//                     (If the orientation sensor is missing: left button = turn left,
//                     right button = turn right.)
//
//  3. PUPPET (pink)   HOLD a button and tilt: the robot's body leans the same way, live.
//                     The speaker turns into a theremin: tilt changes the pitch.
//
//  4. VOICE (orange)  Talk to the robot. Teach each word first (word list: voice.h):
//                     left tap    -> next word          left HOLD -> teach it (say it after each beep, 3 times)
//                     left double -> forget that word
//                     HOLD RIGHT and say a word -> the robot does it.
//
//  5. GAME (yellow)   Four games with the robot: Quick Draw, Coconut Says, Red Light
//                     Green Light, Hot Potato.  Left tap = next game, right tap = start.
//                     Rules: games.h
//
//  6. ARCADE (purple) The controller is the gamepad for the game on the laptop
//                     (arcade/index.html). Starts by itself when the game connects.
//                     Details: arcade.h
//
//  7. SHOUT (orange)  Drive with your voice: louder = faster, low note = left, high note = right.
//                     Right tap = start / stop.  Details: shout.h
//
//  8. GUIDE (white)   The instructions, on the screen. HOLD BOTH buttons for a second to jump
//                     here from any mode. Right tap = next page.  Details: guide.h
//
// The speaker chirps for the robot's mood, button presses, mode changes and arrivals.
// ============================================================================

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "config.h"
#include "st7735_tft.h"
#include "button.h"
#include "neopixel.h"
#include "i2c_software.h"
#include "icm40608.h"
#include "screen/controller-tft.h"
#include "speaker.h"
#include "microphone.h"
#include "voice.h"

// ---------------- hardware ----------------
ST7735_TFT tft(ATECH_TFT_SCLK, ATECH_TFT_CS, ATECH_TFT_MOSI, ATECH_TFT_DC);
ButtonModule btnL(ATECH_BTN_L_PIN, ATECH_BTN_L_LED);
ButtonModule btnR(ATECH_BTN_R_PIN, ATECH_BTN_R_LED);
NeoPixelGrid gridL(ATECH_GRID_L_PIN_A, ATECH_GRID_L_PIN_B);
NeoPixelGrid gridR(ATECH_GRID_R_PIN_A, ATECH_GRID_R_PIN_B);
SoftwareI2C imuBus(ATECH_IMU_SDA, ATECH_IMU_SCL);
ICM40608 imu(&imuBus);
bool imuOk = false;
Speaker spk(ATECH_SPK_BCLK, ATECH_SPK_LRCLK, ATECH_SPK_DIN);
Microphone mic(ATECH_MIC_LR, ATECH_MIC_WS, ATECH_MIC_SCK, ATECH_MIC_SD);

// ---------------- sounds (RTTTL ringtone strings: d = default note length, o = octave, b = tempo) ----------------
void sfx(const char* tune) { if (ATECH_SOUND_ENABLED) spk.playRTTTL(tune); }
#define SFX_BOOT     "boot:d=16,o=5,b=200:c,e,g,c6,8e6"
#define SFX_LINK     "link:d=16,o=5,b=220:g,c6,8e6"
#define SFX_LOST     "lost:d=16,o=5,b=200:e,c,8g4"
#define SFX_TAP      "tap:d=32,o=6,b=220:e"
#define SFX_OK       "ok:d=16,o=6,b=240:c,e,g"
#define SFX_NOPE     "nope:d=8,o=4,b=220:e,c"
#define SFX_BEEP     "beep:d=16,o=6,b=200:a"
#define SFX_LEARNED  "learn:d=16,o=5,b=240:c,g,c6,e6,8g6"
#define SFX_ARRIVED  "win:d=16,o=5,b=180:c,e,g,8c6,g,4c6"
#define SFX_PARTY    "party:d=8,o=5,b=200:c,e,g,e,c6,g,e,g,c,e,g,e,4c6"
const char* const SFX_MODE[] = {"m:d=16,o=5,b=220:c,e", "m:d=16,o=5,b=220:e,g", "m:d=16,o=5,b=220:g,b", "m:d=16,o=5,b=220:c6,e6", "m:d=16,o=5,b=220:c,g,c6", "m:d=16,o=5,b=220:c,e,g,c6", "m:d=16,o=5,b=220:c6,g,c6", "m:d=16,o=6,b=220:c,c"};

// ---------------- robot link ----------------
enum RobotHoming { RH_IDLE = 0, RH_WALKING = 1, RH_ARRIVED = 2, RH_FAILED = 3, RH_SCANNING = 4 };
WiFiUDP udp;
bool udpStarted = false, wasConnected = false;
unsigned long lastWifiAttemptMs = 0, lastReplyMs = 0;
long session = 0;            // homing session id (changes per "come here")
long ctrlSeq = 0;            // id of the last one-shot command
bool calling = false;        // asking the robot to come
int robotHoming = RH_IDLE;
String robotFace = "idle";
String robotCmd = "";
bool robotAlive = false;

// ---------------- signal strength (median of 5, sent to the robot for homing) ----------------
int rawWindow[5]; int rawCount = 0, rawHead = 0; int medianRssi = -100; float smoothRssi = -100.0f;

// ---------------- modes ----------------
enum Mode : uint8_t { MODE_PET = 0, MODE_DRIVE = 1, MODE_PUPPET = 2, MODE_VOICE = 3, MODE_GAME = 4, MODE_ARCADE = 5, MODE_SHOUT = 6, MODE_GUIDE = 7, MODE_COUNT = 8 };
Mode mode = MODE_PET;
const char* const MODE_NAMES[] = {"PET", "DRIVE", "PUPPET", "VOICE", "GAME", "ARCADE", "SHOUT", "GUIDE"};
const CtrlColor MODE_COLORS[] = {{0, 200, 255}, {0, 255, 120}, {255, 60, 200}, {255, 150, 0}, {255, 220, 0}, {150, 80, 255}, {255, 120, 0}, {255, 255, 255}};

// ---------------- voice mode ----------------
int voiceSel = 0;                    // word selected on the screen
int teachRemaining = 0;              // examples still to record in this teaching round
unsigned long pttUntil = 0;          // right button held (or just released): commands are obeyed
unsigned long lastSpeakerMs = 0;     // the mic must not listen to our own speaker
char voiceMsg[20] = "";              // last result shown on the screen
unsigned long voiceMsgUntil = 0;
void voiceSay(const char* msg, unsigned long ms = 2500) { strlcpy(voiceMsg, msg, sizeof(voiceMsg)); voiceMsgUntil = millis() + ms; }

bool chordActive = false;            // both buttons are (or were just) down
unsigned long ignoreGesturesUntil = 0;
bool driving = false;                // DRIVE: currently sending a direction
const char* driveDir = "";           // for the LED arrows
bool wasFaceDown = false;
unsigned long lastShakeMs = 0;
unsigned long flashLUntil = 0, flashRUntil = 0, celebrateUntil = 0;
float tiltPitch = 0.0f, tiltRoll = 0.0f;

unsigned long lastSendMs = 0, lastStreamMs = 0, lastScreenMs = 0, lastLedMs = 0, lastPrintMs = 0;

// ============================================================================
// Robot link
// ============================================================================
void startWifi() {
  Serial.printf("[WiFi] Connecting to \"%s\"...\n", AP_SSID);
  WiFi.disconnect();
  WiFi.begin(AP_SSID, AP_PASS);
  lastWifiAttemptMs = millis();
}

void updateWifi() {
  bool connected = (WiFi.status() == WL_CONNECTED);
  if (connected && !wasConnected) {
    Serial.printf("[WiFi] Connected to the robot (%s), RSSI %d dBm\n", WiFi.gatewayIP().toString().c_str(), WiFi.RSSI());
    if (!udpStarted) { udp.begin(HOMING_UDP_PORT); udpStarted = true; }
    rawCount = rawHead = 0;
    sfx(SFX_LINK);
  } else if (!connected && wasConnected) {
    Serial.println("[WiFi] Lost the robot. Reconnecting...");
    calling = false;
    sfx(SFX_LOST);
    startWifi();
  } else if (!connected && millis() - lastWifiAttemptMs > 5000) {
    startWifi();                       // robot off or out of range: keep trying forever
  }
  wasConnected = connected;
}

bool robotOnline() { return WiFi.status() == WL_CONNECTED && udpStarted; }

void sendPacket(const char* text) {
  if (!robotOnline()) return;
  udp.beginPacket(WiFi.gatewayIP(), HOMING_UDP_PORT);
  udp.print(text);
  udp.endPacket();
}

// One-shot command (button press). Sent 3 times; the robot runs it once (same seq).
void sendCommand(const char* cmd) {
  if (!robotOnline()) { Serial.printf("[Cmd] '%s' ignored: robot not connected\n", cmd); return; }
  ctrlSeq++;
  char buf[48];
  snprintf(buf, sizeof(buf), "CTRL %ld %s", ctrlSeq, cmd);
  for (int i = 0; i < 3; i++) { sendPacket(buf); delay(4); }
  Serial.printf("[Cmd] -> %s\n", cmd);
}

void updateSignal() {
  int raw = WiFi.RSSI();
  rawWindow[rawHead] = raw; rawHead = (rawHead + 1) % 5; if (rawCount < 5) rawCount++;
  int sorted[5];
  for (int i = 0; i < rawCount; i++) sorted[i] = rawWindow[i];
  for (int i = 1; i < rawCount; i++) { int v = sorted[i], j = i - 1; while (j >= 0 && sorted[j] > v) { sorted[j + 1] = sorted[j]; j--; } sorted[j + 1] = v; }
  medianRssi = sorted[rawCount / 2];
  smoothRssi += 0.2f * (medianRssi - smoothRssi);
  if (rawCount == 1) smoothRssi = medianRssi;
}

void readRobotReplies() {
  while (udp.parsePacket() > 0) {
    char buf[96];
    int n = udp.read(buf, sizeof(buf) - 1);
    if (n <= 0) continue;
    buf[n] = '\0';
    long replySession = 0; int state = 0, rssi = 0, alive = 0;
    char face[24] = "idle", cmd[24] = "-";
    int got = sscanf(buf, "STATE %ld %d %d %23s %23s %d", &replySession, &state, &rssi, face, cmd, &alive);
    if (got < 3) continue;
    lastReplyMs = millis();
    if (got >= 5) { robotFace = face; robotCmd = (strcmp(cmd, "-") == 0) ? "" : cmd; }
    if (got >= 6) robotAlive = (alive == 1);
    if (calling && replySession == session) {
      robotHoming = state;
      if (state == RH_ARRIVED) { Serial.println("[Robot] Arrived!"); calling = false; celebrateUntil = millis() + 3000; sfx(SFX_ARRIVED); }
      else if (state == RH_FAILED) { Serial.println("[Robot] Stopped before arriving."); calling = false; }
    }
  }
}

#include "games.h"   // needs the globals and sendCommand() above
#include "arcade.h"  // laptop game link (needs the same globals)
#include "shout.h"   // voice driving
#include "guide.h"   // on-screen instructions

// ============================================================================
// Buttons + tilt
// ============================================================================
void setMode(Mode m) {
  if (driving) { sendCommand("stop"); driving = false; }
  gameAbort();
  shoutAbort();
  mode = m;
  if (m == MODE_GUIDE) guideOpen();
  Serial.printf("[Mode] %s\n", MODE_NAMES[mode]);
  voiceCancelTeach(); teachRemaining = 0; voiceMsg[0] = 0;
  sfx(SFX_MODE[mode]);
  btnL.setColor(MODE_COLORS[mode].r, MODE_COLORS[mode].g, MODE_COLORS[mode].b);
}

void nextMode() {
  Mode m = (Mode)((mode + 1) % MODE_COUNT);
  if (m == MODE_VOICE && !ATECH_VOICE_MODE_ENABLED) m = (Mode)((m + 1) % MODE_COUNT);
  setMode(m);
}

void handlePetGesture(bool left, AtechGesture g) {
  if (left) flashLUntil = millis() + 180; else flashRUntil = millis() + 180;
  switch (g) {
    case GESTURE_TAP:        sfx(SFX_TAP); sendCommand(left ? "wave_left" : "wave_right"); break;
    case GESTURE_DOUBLE_TAP:
      if (left) { sfx(SFX_PARTY); sendCommand("party"); }
      else if (!calling) { session++; calling = true; robotHoming = RH_IDLE; Serial.println("[Cmd] COME HERE"); }
      else { calling = false; Serial.println("[Cmd] cancel come-here"); }
      break;
    case GESTURE_TRIPLE_TAP: sendCommand(left ? "beat" : "echo"); break;
    case GESTURE_LONG_PRESS:
      if (left) { calling = false; sendCommand("stop"); }
      else sendCommand(robotAlive ? "alive_off" : "alive_on");
      break;
    default: break;
  }
}

// A recognised word -> robot command
void runVoiceWord(int slot) {
  const char* cmd = VOICE_WORDS[slot].cmd;
  if (strcmp(cmd, "come") == 0) {
    if (!calling) { session++; calling = true; robotHoming = RH_IDLE; Serial.println("[Cmd] COME HERE (voice)"); }
  } else {
    if (strcmp(cmd, "stop") == 0) calling = false;
    sendCommand(cmd);
  }
}

// VOICE mode buttons. Left = pick / teach / forget a word. Right (held) = push-to-talk.
void handleVoiceButtons(bool r, AtechGesture gl, unsigned long now) {
  if (r) pttUntil = now + 1200;                 // stays "armed" a moment after release, the result arrives ~0.3 s after you stop talking
  if (!voiceReady()) return;
  if (gl == GESTURE_TAP) {
    voiceCancelTeach(); teachRemaining = 0;
    voiceSel = (voiceSel + 1) % WR_SLOTS;
    voiceMsg[0] = 0;
    sfx(SFX_TAP);
  } else if (gl == GESTURE_LONG_PRESS) {
    teachRemaining = max(1, WR_TEMPLATES - voiceExamples(voiceSel));
    voiceTeach(voiceSel);
    voiceSay("SAY IT NOW", 10000);
    sfx(SFX_BEEP);
  } else if (gl == GESTURE_DOUBLE_TAP) {
    voiceCancelTeach(); teachRemaining = 0;
    voiceForget(voiceSel);
    voiceSay("forgotten");
    sfx(SFX_NOPE);
  }
}

void updateVoice(unsigned long now) {
  if (spk.isPlaying()) lastSpeakerMs = now;
  voiceListen(mode == MODE_VOICE && now - lastSpeakerMs > 250);

  int slot = -1;
  VoiceEvent e = voicePoll(slot);
  if (e == VOICE_NONE || mode != MODE_VOICE) return;
  bool armed = !ATECH_VOICE_PUSH_TO_TALK || now < pttUntil;
  char buf[20];
  if (e == VOICE_TAUGHT) {
    if (--teachRemaining > 0) {                 // keep going until the word has all its examples
      voiceTeach(slot);
      snprintf(buf, sizeof(buf), "AGAIN (%d/%d)", voiceExamples(slot), WR_TEMPLATES);
      voiceSay(buf, 10000);
      sfx(SFX_BEEP);
    } else {
      teachRemaining = 0;
      voiceSay("LEARNED!");
      sfx(SFX_LEARNED);
    }
  } else if (e == VOICE_TEACH_TIMEOUT) {
    teachRemaining = 0;
    voiceSay("heard nothing");
    sfx(SFX_NOPE);
  } else if (e == VOICE_HEARD && armed) {
    voiceSel = slot;
    snprintf(buf, sizeof(buf), "> %s", VOICE_WORDS[slot].cmd);
    voiceSay(buf);
    flashLUntil = flashRUntil = now + 250;
    sfx(SFX_OK);
    runVoiceWord(slot);
  } else if (e == VOICE_UNSURE && armed) {
    voiceSay("??");
    sfx(SFX_NOPE);
  }
}

void updateButtonsAndTilt() {
  unsigned long now = millis();
  bool l = btnL.isPressed(), r = btnR.isPressed();
  AtechGesture gl = btnL.getGesture(), gr = btnR.getGesture();   // must be called every loop

  // ---- both buttons: short press = next mode, held for a second = GUIDE ----
  static unsigned long chordStartMs = 0;
  static bool chordToGuide = false;
  if (l && r) {
    if (!chordActive) { chordActive = true; chordStartMs = now; chordToGuide = false; }
    else if (!chordToGuide && now - chordStartMs > 1000) { chordToGuide = true; if (mode != MODE_GUIDE) setMode(MODE_GUIDE); }
    return;
  }
  if (chordActive) {
    if (!l && !r) { if (!chordToGuide) nextMode(); chordActive = false; ignoreGesturesUntil = now + 600; }
    return;
  }
  if (now < ignoreGesturesUntil) return;

  // ---- tilt (only meaningful with the orientation sensor) ----
  if (imuOk) {
    float p = imu.getPitch(), rl = imu.getRoll();
    if (ATECH_TILT_SWAP_AXES) { float t = p; p = rl; rl = t; }
    tiltPitch += 0.3f * (ATECH_TILT_PITCH_SIGN * p - tiltPitch);
    tiltRoll  += 0.3f * (ATECH_TILT_ROLL_SIGN * rl - tiltRoll);
  }

  if (mode == MODE_PET) {
    if (gl != GESTURE_NONE) handlePetGesture(true, gl);
    if (gr != GESTURE_NONE) handlePetGesture(false, gr);
    if (imuOk) {
      bool faceDown = strcmp(imu.getOrientationName(), "face_down") == 0;
      if (faceDown && !wasFaceDown) { sendCommand("rest"); wasFaceDown = true; }
      else if (!faceDown && wasFaceDown && strcmp(imu.getOrientationName(), "face_up") == 0) { sendCommand("stand"); wasFaceDown = false; }
      if (imu.wasShaken() && !faceDown && now - lastShakeMs > 3000) { lastShakeMs = now; sendCommand("wiggle"); }
    }
    return;
  }

  if (mode == MODE_VOICE) { handleVoiceButtons(r, gl, now); return; }
  if (mode == MODE_GAME) { gameUpdate(now, l, r); return; }
  if (mode == MODE_ARCADE) { arcadeUpdate(now, l, r); return; }
  if (mode == MODE_SHOUT) { shoutUpdate(now, gl, gr); return; }
  if (mode == MODE_GUIDE) { guideUpdate(now, l, r, gl, gr); return; }

  // ---- DRIVE / PUPPET: a quick tap still waves a leg; HOLDING a button drives / leans ----
  if (gl == GESTURE_TAP) { flashLUntil = now + 180; sendCommand("wave_left"); }
  if (gr == GESTURE_TAP) { flashRUntil = now + 180; sendCommand("wave_right"); }
  static unsigned long pressStartMs = 0;
  if (l || r) { if (pressStartMs == 0) pressStartMs = now; } else pressStartMs = 0;
  bool held = (pressStartMs != 0) && (now - pressStartMs >= ATECH_HOLD_START_MS);
  if (mode == MODE_DRIVE) {
    const char* dir = "";
    if (held && imuOk) {
      // Holding = forward. Tilt sideways to turn, tilt back to reverse (the stronger tilt wins).
      dir = "cpg_trot";
      if (fabsf(tiltRoll) > ATECH_DRIVE_TILT_DEG && fabsf(tiltRoll) >= fabsf(tiltPitch)) dir = (tiltRoll > 0) ? "spin_right" : "spin_left";
      else if (tiltPitch < -ATECH_DRIVE_TILT_DEG) dir = "cpg_rev";
    } else if (held) {
      dir = l ? "spin_left" : "spin_right";       // no orientation sensor: buttons steer
    }
    if (strcmp(dir, driveDir) != 0) Serial.printf("[Drive] %s (tilt p %.0f r %.0f)\n", dir[0] ? dir : "released", tiltPitch, tiltRoll);
    driveDir = dir;
    if (dir[0] && now - lastStreamMs >= 80) {
      lastStreamMs = now;
      char buf[32]; snprintf(buf, sizeof(buf), "DRIVE %s", dir);
      sendPacket(buf);
      driving = true;
    } else if (!dir[0] && driving) {
      driving = false;
      sendCommand("stop");
    }
  } else if (mode == MODE_PUPPET) {
    driveDir = held ? "lean" : "";
    if (held && now - lastStreamMs >= 70) {
      lastStreamMs = now;
      // whole numbers keep the packet simple for the robot to read
      char buf[40]; snprintf(buf, sizeof(buf), "LEAN %d %d", (int)lroundf(tiltPitch), (int)lroundf(tiltRoll));
      sendPacket(buf);
      if (!driving) Serial.printf("[Puppet] streaming tilt (p %.0f r %.0f)\n", tiltPitch, tiltRoll);
      driving = true;
      // theremin: roll bends the pitch over two octaves, pitch tilt adds a little vibrato
      if (ATECH_SOUND_ENABLED) spk.playTone(392.0f * powf(2.0f, constrain(tiltRoll, -40.0f, 40.0f) / 40.0f) + tiltPitch * 1.5f, 160);
    } else if (!held && driving) {
      driving = false;               // robot stands up by itself when the stream stops
      Serial.println("[Puppet] released");
    }
  }
}

// ============================================================================
// LED grids ("eyes") and button lights
// ============================================================================
void gridFill(NeoPixelGrid& g, CtrlColor c, float k) { g.setAll((uint8_t)(c.r * k), (uint8_t)(c.g * k), (uint8_t)(c.b * k)); }

void gridArrow(NeoPixelGrid& g, const char* dir, CtrlColor c) {
  g.clear();
  if (!dir[0]) { g.setPixelXY(1, 1, c.r / 4, c.g / 4, c.b / 4); return; }
  g.setPixelXY(1, 1, c.r, c.g, c.b);
  if (strcmp(dir, "cpg_trot") == 0) g.setRow(0, c.r, c.g, c.b);
  else if (strcmp(dir, "cpg_rev") == 0) g.setRow(2, c.r, c.g, c.b);
  else if (strcmp(dir, "spin_left") == 0) g.setColumn(0, c.r, c.g, c.b);
  else if (strcmp(dir, "spin_right") == 0) g.setColumn(2, c.r, c.g, c.b);
}

void updateLeds(CtrlEmotion emo) {
  unsigned long now = millis();
  CtrlColor c = emotionColor(emo);
  static const uint8_t ring[8][2] = {{0, 0}, {0, 1}, {0, 2}, {1, 2}, {2, 2}, {2, 1}, {2, 0}, {1, 0}};

  if (now < celebrateUntil) {                                   // robot arrived: rainbow party
    for (int i = 0; i < 9; i++) {
      uint8_t h = (uint8_t)(now / 4 + i * 28);
      uint8_t r = (uint8_t)(127 + 127 * sinf(h * 0.0246f)), g = (uint8_t)(127 + 127 * sinf(h * 0.0246f + 2.09f)), b = (uint8_t)(127 + 127 * sinf(h * 0.0246f + 4.19f));
      gridL.setPixel(i, r, g, b); gridR.setPixel(8 - i, r, g, b);
    }
  } else if (!robotOnline()) {                                  // searching: one red dot circling
    gridL.clear(); gridR.clear();
    int k = (now / 150) % 8;
    gridL.setPixelXY(ring[k][0], ring[k][1], 120, 0, 0); gridR.setPixelXY(ring[7 - k][0], ring[7 - k][1], 120, 0, 0);
  } else if (calling) {                                         // come here: blue radar sweep, faster when closer
    gridL.clear(); gridR.clear();
    int speed = constrain(map((int)smoothRssi, -80, -40, 160, 40), 40, 160);
    int k = (now / speed) % 8;
    for (int t = 0; t < 3; t++) {
      int idx = (k - t + 8) % 8; uint8_t v = 255 >> (t * 2);
      gridL.setPixelXY(ring[idx][0], ring[idx][1], 0, v / 3, v); gridR.setPixelXY(ring[idx][0], ring[idx][1], 0, v / 3, v);
    }
  } else if (mode == MODE_DRIVE) {
    gridArrow(gridL, driveDir, MODE_COLORS[MODE_DRIVE]); gridArrow(gridR, driveDir, MODE_COLORS[MODE_DRIVE]);
  } else if (mode == MODE_PUPPET) {                             // bubble level: the dot follows the tilt
    gridL.clear(); gridR.clear();
    int row = constrain(1 - (int)lroundf(tiltPitch / 15.0f), 0, 2), col = constrain(1 + (int)lroundf(tiltRoll / 15.0f), 0, 2);
    CtrlColor m = MODE_COLORS[MODE_PUPPET];
    gridL.setPixelXY(row, col, m.r, m.g, m.b); gridR.setPixelXY(row, col, m.r, m.g, m.b);
  } else if (mode == MODE_GAME) {
    gameLeds(gridL, gridR);
  } else if (mode == MODE_ARCADE) {
    arcadeLeds(gridL, gridR, now);
  } else if (mode == MODE_SHOUT) {
    shoutLeds(gridL, gridR, now);
  } else if (mode == MODE_GUIDE) {
    guideLeds(gridL, gridR);
  } else if (mode == MODE_VOICE) {                              // sound meter: more pixels = louder; red while you hold to talk
    gridL.clear(); gridR.clear();
    bool armed = now < pttUntil, teaching = voiceTeachSlot() >= 0;
    CtrlColor m = teaching ? CtrlColor{255, 255, 255} : armed ? CtrlColor{255, 30, 30} : MODE_COLORS[MODE_VOICE];
    int lit = constrain((int)((voiceLevelDb() + 55.0f) / 5.0f), armed || teaching ? 1 : 0, 9);
    for (int i = 0; i < lit; i++) { gridL.setPixelXY(2 - i / 3, i % 3, m.r, m.g, m.b); gridR.setPixelXY(2 - i / 3, i % 3, m.r, m.g, m.b); }
  } else {                                                      // PET: the grids are the robot's eyes (they flare up with sound)
    bool blink = (now % 3400) < 140;
    float breathe = 0.55f + 0.45f * sinf(now / 600.0f);
    breathe = constrain(breathe * 0.7f + constrain((voiceLevelDb() + 40.0f) / 25.0f, 0.0f, 1.0f), 0.1f, 1.0f);
    if (blink) { gridL.clear(); gridR.clear(); gridL.setRow(1, c.r, c.g, c.b); gridR.setRow(1, c.r, c.g, c.b); }
    else { gridFill(gridL, c, breathe); gridFill(gridR, c, breathe); }
  }
  if (now < flashLUntil) gridL.setAll(255, 255, 255);          // button feedback
  if (now < flashRUntil) gridR.setAll(255, 255, 255);
  gridL.show(); gridR.show();

  // right button light = link state; left button light = mode colour (set in nextMode)
  if (!robotOnline()) { if ((now / 400) % 2) btnR.setColor(255, 0, 0); else btnR.off(); }
  else if (calling)   { if ((now / 250) % 2) btnR.setColor(0, 80, 255); else btnR.off(); }
  else if (mode == MODE_VOICE && now < pttUntil) btnR.setColor(255, 255, 255);   // listening for a command
  else btnR.setColor(0, 255, 60);

  // games can take over both button lights: white = your turn, dark = wait
  if (mode == MODE_GAME && gameTurnLight == 1) { btnL.setColor(255, 255, 255); btnR.setColor(255, 255, 255); }
  else if (mode == MODE_GAME && gameTurnLight == 0) { btnL.off(); btnR.off(); }
  else btnL.setColor(MODE_COLORS[mode].r, MODE_COLORS[mode].g, MODE_COLORS[mode].b);
}

// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n--- Coconut Remote (" ATECH_BOARD_NAME ") ---");

  tft.begin();
  tft.setRotation(ATECH_TFT_ROTATION);
  tft.clear();
  tft.displayText("Coconut Remote", 8, 30, 1, ST7735_TFT::COLOR_CYAN);
  tft.display();

  btnL.begin(); btnR.begin();
  btnL.setColor(MODE_COLORS[mode].r, MODE_COLORS[mode].g, MODE_COLORS[mode].b);
  gridL.begin(); gridR.begin();
  gridL.setBrightness(ATECH_LED_BRIGHTNESS); gridR.setBrightness(ATECH_LED_BRIGHTNESS);

  imuBus.begin(100000);
  imuOk = imu.begin();
  Serial.printf("[IMU] %s\n", imuOk ? imu.getChipName() : "orientation sensor NOT found on port 11 (tilt features off)");

  spk.begin();
  spk.setVolume(ATECH_VOLUME);
  mic.begin();
  voiceBegin(mic);
  randomSeed(esp_random());
  gameBegin();
  sfx(SFX_BOOT);

  session = (long)(esp_random() & 0x7FFF);
  ctrlSeq = (long)(esp_random() & 0x7FFF);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  startWifi();
}

void loop() {
  unsigned long now = millis();
  updateWifi();
  arcadePoll(now);
  updateButtonsAndTilt();
  updateVoice(now);

  if (robotOnline()) {
    readRobotReplies();
    if (now - lastSendMs >= 100) {                 // 10x per second: signal strength + come-here flag
      lastSendMs = now;
      updateSignal();
      char buf[48];
      snprintf(buf, sizeof(buf), "SESAME %ld %d %d", session, calling ? 1 : 0, medianRssi);
      sendPacket(buf);
    }
  }

  bool linked = robotOnline() && (now - lastReplyMs < 2500);
  CtrlEmotion emo = linked ? emotionFromFace(robotFace) : CE_OFFLINE;
  if (calling && linked) emo = (robotHoming == RH_SCANNING) ? CE_THINK : CE_FOCUS;
  if (now < celebrateUntil) emo = CE_LOVE;

  // The robot's mood changed -> a little chirp (not in VOICE mode: the mic is listening there)
  static CtrlEmotion lastEmo = CE_OFFLINE;
  static unsigned long lastChirpMs = 0;
  if (emo != lastEmo) {
    if (mode != MODE_VOICE && mode != MODE_GAME && mode != MODE_ARCADE && mode != MODE_SHOUT && now - lastChirpMs > 1500 && !spk.isPlaying()) {
      lastChirpMs = now;
      switch (emo) {
        case CE_HAPPY:     sfx("e:d=16,o=6,b=240:c,e"); break;
        case CE_LOVE:      sfx("e:d=16,o=6,b=200:e,g,8c7"); break;
        case CE_EXCITED:   sfx("e:d=32,o=6,b=240:c,e,g,c7,g,c7"); break;
        case CE_SAD:       sfx("e:d=8,o=5,b=160:e,d,4c"); break;
        case CE_ANGRY:     sfx("e:d=16,o=4,b=240:c,c,c,8c"); break;
        case CE_SURPRISED: sfx("e:d=32,o=6,b=240:c,g,c7"); break;
        case CE_SLEEPY:    sfx("e:d=4,o=4,b=120:g,e"); break;
        case CE_THINK:     sfx("e:d=16,o=5,b=180:g,p,g"); break;
        default: break;
      }
    }
    lastEmo = emo;
  }

  if (now - lastLedMs >= 40) { lastLedMs = now; updateLeds(emo); }

  if (now - lastScreenMs >= 100) {
    lastScreenMs = now;
    tft.clear();
    if (mode == MODE_VOICE) {
      // word picker, examples taught, result line and a live mic bar instead of the face
      const VoiceWord& w = VOICE_WORDS[voiceSel];
      int ex = voiceExamples(voiceSel);
      bool teaching = voiceTeachSlot() >= 0, armed = now < pttUntil;
      tft.displayText(w.name, 4, 4, strlen(w.name) <= 8 ? 2 : 1, ST7735_TFT::COLOR_WHITE);
      for (int i = 0; i < WR_TEMPLATES; i++) {
        if (i < ex) tft.fillCircle(8 + i * 12, 28, 4, ST7735_TFT::COLOR_GREEN); else tft.drawRect(4 + i * 12, 24, 9, 9, rgb565(110, 110, 110));
      }
      char num[8]; snprintf(num, sizeof(num), "%d/%d", voiceSel + 1, WR_SLOTS);
      tft.displayText(num, 78, 25, 1, rgb565(150, 150, 150));
      const char* line = !voiceReady() ? "mic not ready" : (now < voiceMsgUntil && voiceMsg[0]) ? voiceMsg
                         : teaching ? "SAY IT NOW" : armed ? "LISTENING..." : ex == 0 ? "L hold: teach" : "R hold: talk";
      tft.displayText(line, 4, 40, 1, teaching ? ST7735_TFT::COLOR_YELLOW : armed ? ST7735_TFT::COLOR_RED : ST7735_TFT::COLOR_ORANGE);
      int bar = constrain((int)((voiceLevelDb() + 60.0f) * 1.8f), 0, 96);
      tft.drawRect(3, 56, 98, 8, rgb565(80, 80, 80));
      tft.fillRect(4, 57, bar, 6, voiceInSpeech() ? ST7735_TFT::COLOR_GREEN : rgb565(0, 150, 200));
      tft.displayText("L tap: next word", 4, 69, 1, rgb565(120, 120, 120));
    } else if (mode == MODE_GAME) {
      gameDraw(tft);
    } else if (mode == MODE_ARCADE) {
      arcadeDraw(tft, now);
    } else if (mode == MODE_SHOUT) {
      shoutDraw(tft);
    } else if (mode == MODE_GUIDE) {
      guideDraw(tft);                    // uses the whole screen
    } else {
      drawControllerFace(tft, emo, now);
    }
    if (mode != MODE_GUIDE) drawControllerStatus(tft, MODE_NAMES[mode], rgb565(MODE_COLORS[mode]), linked, (int)lroundf(smoothRssi), robotCmd, calling, robotAlive);
    if (mode == MODE_PET && now < 12000) tft.displayText("hold both: GUIDE", 2, 71, 1, ST7735_TFT::COLOR_WHITE);   // for people who are new
    if (mode == MODE_DRIVE || mode == MODE_PUPPET) {   // live tilt + what is being sent, so you can see it react
      const char* act = !driveDir[0] ? "HOLD BTN" : !strcmp(driveDir, "cpg_trot") ? "FORWARD" : !strcmp(driveDir, "cpg_rev") ? "REVERSE"
                        : !strcmp(driveDir, "spin_left") ? "LEFT" : !strcmp(driveDir, "spin_right") ? "RIGHT" : "LEANING";
      tft.fillRect(106, 58, 54, 22, 0x0000);
      tft.displayText(act, 106, 60, 1, driveDir[0] ? ST7735_TFT::COLOR_YELLOW : rgb565(150, 150, 150));
      char tl[16]; snprintf(tl, sizeof(tl), imuOk ? "%+03d %+03d" : "no tilt", (int)tiltPitch, (int)tiltRoll);
      tft.displayText(tl, 106, 71, 1, ST7735_TFT::COLOR_WHITE);
    }
    tft.display();
  }

  if (now - lastPrintMs >= 2000) {
    lastPrintMs = now;
    Serial.printf("[%s] link %s | RSSI %d | robot face '%s' cmd '%s' | tilt p %.0f r %.0f | L %d R %d\n",
                  MODE_NAMES[mode], linked ? "OK" : "--", medianRssi, robotFace.c_str(), robotCmd.c_str(),
                  tiltPitch, tiltRoll, btnL.isPressed(), btnR.isPressed());
  }
  delay(4);
}

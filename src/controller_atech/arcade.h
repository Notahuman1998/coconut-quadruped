#ifndef COCONUT_REMOTE_ARCADE_H
#define COCONUT_REMOTE_ARCADE_H

// ============================================================================
// --- ARCADE MODE: THE CONTROLLER BECOMES A GAMEPAD FOR A GAME ON THE LAPTOP ---
// ============================================================================
// The game lives in the arcade/ folder (open arcade/index.html in Chrome).
// The controller sends its tilt, shake, buttons and microphone level 50 times
// per second, and the game sends back small "FX" lines (flash the LEDs, play a
// jingle, show the score, make the robot do a move).
//
// Two ways to connect, the lines are the same on both:
//   USB    the laptop reads / writes the serial port (Web Serial in Chrome).
//          The robot is still reached through the controller's own Wi-Fi link.
//   Wi-Fi  the laptop joins the robot's Wi-Fi and runs arcade/server.py, which
//          talks UDP on port ARCADE_UDP_PORT.
//
// Controller -> game:   PAD <pitch*10> <roll*10> <shake*100> <gyro> <buttons> <mic dB> <robot linked>
//                       (buttons: 1 = left, 2 = right, 3 = both)
// Game -> controller:   FX hi                      "I am here" (send about once a second)
//                       FX bot <command>           robot does a move (wave_left, dance, ...)
//                       FX lean <pitch> <roll>     robot leans its body that many degrees (keep sending while leaning)
//                       FX led <rrggbb> <ms>       flash both LED grids
//                       FX sfx <ok|nope|win|lose|beep|tap|party>
//                       FX st <score> <lives>      score on the screen, lives on the left grid
//                       FX txt <big>|<line 2>|<line 3>
//
// The first "FX hi" switches the controller to ARCADE mode by itself.
// Included by main.cpp after its globals and games.h.
// ============================================================================

#define ARCADE_UDP_PORT 4211
#define ARCADE_HOST_TIMEOUT_MS 3000UL   // no "FX" line for this long = the laptop is gone
#define ARCADE_PAD_PERIOD_MS 20UL       // 50 PAD lines per second

void setMode(Mode m);                   // main.cpp

static WiFiUDP arcUdp;
static bool arcUdpStarted = false;
static IPAddress arcHostIp;
static uint16_t arcHostPort = 0;
static bool arcSerialSeen = false, arcUdpSeen = false;
static unsigned long arcSerialSeenMs = 0, arcUdpSeenMs = 0, arcLastPadMs = 0;
static float arcShakePeak = 0.0f, arcGyroPeak = 0.0f;   // strongest value since the last PAD line
static char arcBig[10] = "ARCADE", arcL2[18] = "open the game", arcL3[18] = "on the laptop";
static int arcScore = -1, arcLives = 0;
static uint8_t arcLedR = 0, arcLedG = 0, arcLedB = 0;
static unsigned long arcLedUntil = 0;

static bool arcadeSerialAlive(unsigned long now) { return arcSerialSeen && now - arcSerialSeenMs < ARCADE_HOST_TIMEOUT_MS; }
static bool arcadeUdpAlive(unsigned long now) { return arcUdpSeen && now - arcUdpSeenMs < ARCADE_HOST_TIMEOUT_MS; }
inline bool arcadeHostAlive(unsigned long now) { return arcadeSerialAlive(now) || arcadeUdpAlive(now); }

static void arcadeSfx(const char* name) {
  if (!strcmp(name, "ok")) sfx(SFX_OK);
  else if (!strcmp(name, "nope")) sfx(SFX_NOPE);
  else if (!strcmp(name, "win")) sfx(SFX_ARRIVED);
  else if (!strcmp(name, "lose")) sfx("lose:d=8,o=4,b=160:g,e,4c");
  else if (!strcmp(name, "beep")) sfx(SFX_BEEP);
  else if (!strcmp(name, "tap")) sfx(SFX_TAP);
  else if (!strcmp(name, "party")) sfx(SFX_PARTY);
}

// One line from the laptop
static void arcadeHandle(char* s, bool viaUdp, unsigned long now) {
  if (strncmp(s, "FX ", 3) != 0) return;
  bool wasAlive = arcadeHostAlive(now);
  if (viaUdp) { arcUdpSeen = true; arcUdpSeenMs = now; } else { arcSerialSeen = true; arcSerialSeenMs = now; }
  if (!wasAlive) {
    Serial.printf("[Arcade] laptop connected (%s)\n", viaUdp ? "Wi-Fi" : "USB");
    if (mode != MODE_ARCADE) setMode(MODE_ARCADE);
  }
  char* a = s + 3;
  if (!strncmp(a, "bot ", 4)) {
    if (strlen(a + 4) < 24) sendCommand(a + 4);
  } else if (!strncmp(a, "lean ", 5)) {          // body leans (puppet mode); send it ~10x per second while leaning
    int p = 0, r = 0;
    if (sscanf(a + 5, "%d %d", &p, &r) == 2) {
      char pkt[40];
      snprintf(pkt, sizeof(pkt), "LEAN %d %d", constrain(p, -45, 45), constrain(r, -45, 45));
      sendPacket(pkt);
    }
  } else if (!strncmp(a, "led ", 4)) {
    unsigned int rgb = 0; int ms = 300;
    if (sscanf(a + 4, "%x %d", &rgb, &ms) >= 1) {
      arcLedR = (rgb >> 16) & 0xFF; arcLedG = (rgb >> 8) & 0xFF; arcLedB = rgb & 0xFF;
      arcLedUntil = now + (unsigned long)constrain(ms, 20, 5000);
    }
  } else if (!strncmp(a, "sfx ", 4)) {
    arcadeSfx(a + 4);
  } else if (!strncmp(a, "st ", 3)) {
    sscanf(a + 3, "%d %d", &arcScore, &arcLives);
  } else if (!strncmp(a, "txt ", 4)) {
    char* big = a + 4;
    char* l2 = strchr(big, '|');
    char* l3 = nullptr;
    if (l2) { *l2++ = 0; l3 = strchr(l2, '|'); if (l3) *l3++ = 0; }
    strlcpy(arcBig, big, sizeof(arcBig));
    strlcpy(arcL2, l2 ? l2 : "", sizeof(arcL2));
    strlcpy(arcL3, l3 ? l3 : "", sizeof(arcL3));
  }
}

// Call every loop, in every mode: reads "FX" lines from USB and Wi-Fi
inline void arcadePoll(unsigned long now) {
  static char line[96];
  static uint8_t len = 0;
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (len > 0) { line[len] = 0; len = 0; arcadeHandle(line, false, now); }
    } else if (len < sizeof(line) - 1) {
      line[len++] = c;
    } else {
      len = 0;                           // line too long: drop it
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (!arcUdpStarted) { arcUdp.begin(ARCADE_UDP_PORT); arcUdpStarted = true; }
    while (arcUdp.parsePacket() > 0) {
      char buf[96];
      int n = arcUdp.read(buf, sizeof(buf) - 1);
      if (n <= 0) continue;
      while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) n--;
      buf[n] = 0;
      arcHostIp = arcUdp.remoteIP();
      arcHostPort = arcUdp.remotePort();
      arcadeHandle(buf, true, now);
    }
  }

  if (mode == MODE_ARCADE && imuOk) {    // remember the hardest shake / fastest turn between two PAD lines
    float ax = imu.readAccelX(), ay = imu.readAccelY(), az = imu.readAccelZ();
    float shake = fabsf(sqrtf(ax * ax + ay * ay + az * az) - 1.0f);
    float gx = imu.readGyroX(), gy = imu.readGyroY(), gz = imu.readGyroZ();
    float gyro = sqrtf(gx * gx + gy * gy + gz * gz);
    if (shake > arcShakePeak) arcShakePeak = shake;
    if (gyro > arcGyroPeak) arcGyroPeak = gyro;
  }
}

// MODE_ARCADE only: send the PAD line
inline void arcadeUpdate(unsigned long now, bool l, bool r) {
  if (now - arcLastPadMs < ARCADE_PAD_PERIOD_MS) return;
  arcLastPadMs = now;
  bool viaSerial = arcadeSerialAlive(now), viaUdp = arcadeUdpAlive(now) && arcUdpStarted;
  if (!viaSerial && !viaUdp) return;     // nobody is listening: stay quiet
  bool linked = robotOnline() && (now - lastReplyMs < 2500);
  char buf[72];
  snprintf(buf, sizeof(buf), "PAD %d %d %d %d %d %d %d",
           (int)lroundf(tiltPitch * 10.0f), (int)lroundf(tiltRoll * 10.0f),
           (int)lroundf(arcShakePeak * 100.0f), (int)lroundf(arcGyroPeak),
           (l ? 1 : 0) | (r ? 2 : 0), (int)lroundf(voiceLevelDb()), linked ? 1 : 0);
  arcShakePeak = 0.0f; arcGyroPeak = 0.0f;
  if (viaSerial) Serial.println(buf);
  if (viaUdp) { arcUdp.beginPacket(arcHostIp, arcHostPort); arcUdp.print(buf); arcUdp.endPacket(); }
}

inline void arcadeDraw(ST7735_TFT& t, unsigned long now) {
  if (!arcadeHostAlive(now)) {
    t.displayText("ARCADE", 4, 5, 2, rgb565(170, 110, 255));
    t.displayText("open the game", 4, 28, 1, ST7735_TFT::COLOR_WHITE);
    t.displayText("on the laptop", 4, 41, 1, rgb565(160, 160, 160));
    t.displayText("arcade/index.html", 2, 68, 1, rgb565(130, 130, 130));
    return;
  }
  t.displayText(arcBig, 4, 5, 2, ST7735_TFT::COLOR_YELLOW);
  t.displayText(arcL2, 4, 28, 1, ST7735_TFT::COLOR_WHITE);
  t.displayText(arcL3, 4, 41, 1, rgb565(160, 160, 160));
  if (arcScore >= 0) {
    char buf[20]; snprintf(buf, sizeof(buf), "score %d", arcScore);
    t.displayText(buf, 4, 60, 1, ST7735_TFT::COLOR_GREEN);
  }
}

// Left grid = lives, right grid = a dot that follows the tilt. "FX led" flashes both.
inline void arcadeLeds(NeoPixelGrid& gl, NeoPixelGrid& gr, unsigned long now) {
  if (now < arcLedUntil) { gl.setAll(arcLedR, arcLedG, arcLedB); gr.setAll(arcLedR, arcLedG, arcLedB); return; }
  gl.clear(); gr.clear();
  if (!arcadeHostAlive(now)) {           // waiting for the laptop: slow purple blink
    if ((now / 500) % 2) { gl.setPixelXY(1, 1, 120, 60, 255); gr.setPixelXY(1, 1, 120, 60, 255); }
    return;
  }
  for (int i = 0; i < constrain(arcLives, 0, 9); i++) gl.setPixelXY(2 - i / 3, i % 3, 255, 30, 60);
  int row = constrain(1 - (int)lroundf(tiltPitch / 15.0f), 0, 2), col = constrain(1 + (int)lroundf(tiltRoll / 15.0f), 0, 2);
  gr.setPixelXY(row, col, 170, 110, 255);
}

#endif // COCONUT_REMOTE_ARCADE_H

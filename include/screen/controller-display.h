#pragma once

// ============================================================================
// --- CONTROLLER OLED: SIGNAL STRENGTH + EMOTION FACE (128x64 I2C) ---
// ============================================================================
//  +--------------------------------------------------------------+
//  | [bars] -52dBm  raw-55 ±4        ~~~ signal graph (5 s) ~~~   |  y 0..17
//  |                                 - - - - arrive line - - - -  |
//  |                (eyes)       (eyes)                           |  y 19..55
//  |                      (mouth)                                 |
//  | status text ("Ready - press", "Coming...", "Arrived!")       |  y 56..63
//  +--------------------------------------------------------------+
//
// Screen type and I2C pins are set in config.h (section 9).
// ============================================================================

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include "config.h" // HOMING_ARRIVE_RSSI

#define CTRL_I2C_SDA CONTROLLER_I2C_SDA
#define CTRL_I2C_SCL CONTROLLER_I2C_SCL

#ifdef CONTROLLER_OLED_SH1106
#include <Adafruit_SH110X.h>
Adafruit_SH1106G oled(128, 64, &Wire, -1);
#define OLED_ON SH110X_WHITE
#define OLED_OFF SH110X_BLACK
#else
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
#define OLED_ON SSD1306_WHITE
#define OLED_OFF SSD1306_BLACK
#endif

enum Emotion : uint8_t {
  EMO_SLEEPY,     // looking for the robot
  EMO_HAPPY,      // connected, waiting for a button press
  EMO_FOCUSED,    // robot is on its way, signal not changing much
  EMO_EXCITED,    // robot is on its way and getting closer
  EMO_WORRIED,    // robot is on its way but getting farther
  EMO_LOVE,       // robot arrived
  EMO_SAD         // robot gave up / lost
};

bool oledOk = false;

// ---- Signal history for the graph (one sample every 100 ms = 5 s window) ----
const int GRAPH_W = 50;
int8_t rssiHistory[GRAPH_W];
int historyCount = 0;
int historyHead = 0;

inline void pushRssiHistory(int rssi) {
  rssiHistory[historyHead] = (int8_t)rssi;
  historyHead = (historyHead + 1) % GRAPH_W;
  if (historyCount < GRAPH_W) historyCount++;
}

inline void clearRssiHistory() { historyCount = 0; historyHead = 0; }

// Spread (max - min) of the raw samples in the graph window = how noisy the signal is
inline int rssiNoise() {
  if (historyCount < 2) return 0;
  int lo = 0, hi = -127;
  for (int i = 0; i < historyCount; i++) {
    lo = min(lo, (int)rssiHistory[i]);
    hi = max(hi, (int)rssiHistory[i]);
  }
  return hi - lo;
}

inline bool initControllerDisplay() {
  Wire.begin(CTRL_I2C_SDA, CTRL_I2C_SCL);
  Wire.setClock(400000);

  Serial.printf("[I2C] Scanning SDA=GPIO%d SCL=GPIO%d...\n", CTRL_I2C_SDA, CTRL_I2C_SCL);
  uint8_t addr = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  -> found device at 0x%02X\n", a);
      if (a == 0x3C || a == 0x3D) addr = a;
    }
  }
  if (addr == 0) {
    Serial.printf("  [OLED] No screen at 0x3C/0x3D. Check wiring: SDA->GPIO%d, SCL->GPIO%d, VCC->3V3, GND->GND.\n",
                  CTRL_I2C_SDA, CTRL_I2C_SCL);
    return false;
  }

#ifdef CONTROLLER_OLED_SH1106
  oledOk = oled.begin(addr, true);
#else
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, addr);
#endif
  if (!oledOk) {
    Serial.println("  [OLED] Screen found but failed to start.");
    return false;
  }
  oled.clearDisplay();
  oled.setTextColor(OLED_ON);
  oled.display();
  Serial.printf("  [OLED] Screen started at 0x%02X\n", addr);
  return true;
}

// ---------------------------------------------------------------------------
// Header: signal bars, filtered dBm, raw dBm + noise, scrolling graph
// ---------------------------------------------------------------------------
inline void drawSignalHeader(bool connected, int filtered, int raw) {
  // 4 signal bars
  const int thresholds[4] = {-85, -75, -65, -55};
  for (int i = 0; i < 4; i++) {
    int h = 4 + i * 4;
    int x = i * 4;
    if (connected && filtered > thresholds[i]) oled.fillRect(x, 16 - h, 3, h, OLED_ON);
    else oled.drawRect(x, 16 - h, 3, h, OLED_ON);
  }

  oled.setTextSize(1);
  if (!connected) {
    oled.setCursor(20, 4);
    oled.print("no robot");
    return;
  }
  oled.setCursor(20, 0);
  oled.printf("%ddBm", filtered);
  oled.setCursor(20, 9);
  oled.printf("r%d +-%d", raw, rssiNoise() / 2);

  // Graph box on the right, auto-scaled (min 10 dB span) with the arrive line dotted
  const int gx = 128 - GRAPH_W, gy = 0, gh = 17;
  if (historyCount < 2) return;
  int lo = 0, hi = -127;
  for (int i = 0; i < historyCount; i++) {
    lo = min(lo, (int)rssiHistory[i]);
    hi = max(hi, (int)rssiHistory[i]);
  }
  if (hi - lo < 10) { int mid = (hi + lo) / 2; lo = mid - 5; hi = mid + 5; }

  auto yOf = [&](int v) { return gy + gh - 1 - (int)((long)(v - lo) * (gh - 1) / (hi - lo)); };

  if (HOMING_ARRIVE_RSSI >= lo && HOMING_ARRIVE_RSSI <= hi) {
    int ty = yOf(HOMING_ARRIVE_RSSI);
    for (int x = gx; x < 128; x += 3) oled.drawPixel(x, ty, OLED_ON);
  }
  int start = (historyHead - historyCount + GRAPH_W) % GRAPH_W;
  int px = -1, py = -1;
  for (int i = 0; i < historyCount; i++) {
    int x = gx + (GRAPH_W - historyCount) + i;
    int y = yOf(rssiHistory[(start + i) % GRAPH_W]);
    if (px >= 0) oled.drawLine(px, py, x, y, OLED_ON);
    px = x; py = y;
  }
}

// ---------------------------------------------------------------------------
// Face: two eyes + mouth, drawn with simple shapes
// ---------------------------------------------------------------------------
const int EYE_LX = 42, EYE_RX = 86, EYE_Y = 33, MOUTH_Y = 50;

inline void thickLine(int x0, int y0, int x1, int y1) {
  oled.drawLine(x0, y0, x1, y1, OLED_ON);
  oled.drawLine(x0, y0 + 1, x1, y1 + 1, OLED_ON);
}

inline void eyeOpen(int cx, int h, int lookX) {
  oled.fillRoundRect(cx - 8 + lookX, EYE_Y - h / 2, 16, h, 5, OLED_ON);
}
inline void eyeClosed(int cx) { thickLine(cx - 8, EYE_Y + 2, cx + 8, EYE_Y + 2); }
inline void eyeHappy(int cx) {   // ^ shape
  thickLine(cx - 9, EYE_Y + 4, cx, EYE_Y - 5);
  thickLine(cx, EYE_Y - 5, cx + 9, EYE_Y + 4);
}
inline void heart(int cx, int cy) {
  oled.fillCircle(cx - 4, cy - 2, 4, OLED_ON);
  oled.fillCircle(cx + 4, cy - 2, 4, OLED_ON);
  oled.fillTriangle(cx - 8, cy, cx + 8, cy, cx, cy + 9, OLED_ON);
}
inline void mouthSmile(int w) {
  thickLine(64 - w, MOUTH_Y - 2, 64 - w / 2, MOUTH_Y + 1);
  thickLine(64 - w / 2, MOUTH_Y + 1, 64 + w / 2, MOUTH_Y + 1);
  thickLine(64 + w / 2, MOUTH_Y + 1, 64 + w, MOUTH_Y - 2);
}
inline void mouthFrown(int w) {
  thickLine(64 - w, MOUTH_Y + 2, 64 - w / 2, MOUTH_Y - 1);
  thickLine(64 - w / 2, MOUTH_Y - 1, 64 + w / 2, MOUTH_Y - 1);
  thickLine(64 + w / 2, MOUTH_Y - 1, 64 + w, MOUTH_Y + 2);
}
inline void mouthFlat(int w) { thickLine(64 - w, MOUTH_Y, 64 + w, MOUTH_Y); }

inline void drawFace(Emotion e, unsigned long now) {
  // Blink for 150 ms every ~3.5 s on the open-eyed faces
  bool blink = (now % 3500) < 150;
  // Gentle side-to-side look while the robot is coming
  int look = (int)(3.0f * sinf(now / 400.0f));

  switch (e) {
    case EMO_SLEEPY: {
      eyeClosed(EYE_LX); eyeClosed(EYE_RX);
      mouthFlat(4);
      int bob = (now / 500) % 3;
      oled.setTextSize(1);
      oled.setCursor(102, 22 - bob * 2); oled.print("z");
      oled.setCursor(110, 16 - bob * 2); oled.print("Z");
      break;
    }
    case EMO_HAPPY:
      if (blink) { eyeClosed(EYE_LX); eyeClosed(EYE_RX); }
      else { eyeOpen(EYE_LX, 18, 0); eyeOpen(EYE_RX, 18, 0); }
      mouthSmile(8);
      break;
    case EMO_FOCUSED:
      eyeOpen(EYE_LX, 14, look); eyeOpen(EYE_RX, 14, look);
      // determined brows
      thickLine(EYE_LX - 9, EYE_Y - 13, EYE_LX + 7, EYE_Y - 10);
      thickLine(EYE_RX - 7, EYE_Y - 10, EYE_RX + 9, EYE_Y - 13);
      mouthFlat(6);
      break;
    case EMO_EXCITED:
      eyeOpen(EYE_LX, 20, look); eyeOpen(EYE_RX, 20, look);
      oled.fillCircle(EYE_LX - 3 + look, EYE_Y - 4, 2, OLED_OFF); // eye sparkle
      oled.fillCircle(EYE_RX - 3 + look, EYE_Y - 4, 2, OLED_OFF);
      mouthSmile(11);
      break;
    case EMO_WORRIED:
      eyeOpen(EYE_LX, 14, look); eyeOpen(EYE_RX, 14, look);
      // worried brows (raised in the middle)
      thickLine(EYE_LX - 8, EYE_Y - 10, EYE_LX + 8, EYE_Y - 14);
      thickLine(EYE_RX - 8, EYE_Y - 14, EYE_RX + 8, EYE_Y - 10);
      mouthFrown(5);
      break;
    case EMO_LOVE: {
      bool beat = (now % 600) < 300;
      if (beat) { heart(EYE_LX, EYE_Y - 2); heart(EYE_RX, EYE_Y - 2); }
      else { eyeHappy(EYE_LX); eyeHappy(EYE_RX); }
      mouthSmile(12);
      break;
    }
    case EMO_SAD:
      eyeOpen(EYE_LX, 10, 0); eyeOpen(EYE_RX, 10, 0);
      thickLine(EYE_LX - 8, EYE_Y - 8, EYE_LX + 8, EYE_Y - 12);
      thickLine(EYE_RX - 8, EYE_Y - 12, EYE_RX + 8, EYE_Y - 8);
      if ((now / 700) % 2) oled.fillCircle(EYE_LX + 6, EYE_Y + 10, 2, OLED_ON); // tear
      mouthFrown(8);
      break;
  }
}

inline void drawStatus(const char* text) {
  oled.setTextSize(1);
  int16_t x1, y1; uint16_t w, h;
  oled.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  oled.setCursor((128 - (int)w) / 2, 56);
  oled.print(text);
}

inline void renderControllerScreen(bool connected, int filtered, int raw, Emotion e, const char* status) {
  if (!oledOk) return;
  unsigned long now = millis();
  oled.clearDisplay();
  drawSignalHeader(connected, filtered, raw);
  drawFace(e, now);
  drawStatus(status);
  oled.display();
}

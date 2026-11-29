#pragma once

// ============================================================================
// --- ATECH CONTROLLER 160x80 COLOUR DISPLAY: ROBOT EMOTION + STATUS ---
// ============================================================================
//  +----------------------------------------+-----------------+
//  |                                        | [ PET ]  mode   |
//  |        (eye)          (eye)            | signal bars dBm |
//  |              (mouth)                   | robot command   |
//  +----------------------------------------+-----------------+
//   x 0..103: the robot's current emotion      x 106..159: status
//
// The face follows the face name the robot reports ("happy", "thinking",
// "sleepy"...). Each emotion has its own colour, also used by the LED grids.
// ============================================================================

#include <Arduino.h>
#include "st7735_tft.h"

enum CtrlEmotion : uint8_t {
  CE_OFFLINE, CE_HAPPY, CE_LOVE, CE_EXCITED, CE_SAD, CE_ANGRY, CE_SURPRISED, CE_SLEEPY, CE_THINK, CE_DEAD, CE_FOCUS
};

struct CtrlColor { uint8_t r, g, b; };

inline CtrlColor emotionColor(CtrlEmotion e) {
  switch (e) {
    case CE_HAPPY:     return {0, 200, 255};
    case CE_LOVE:      return {255, 40, 120};
    case CE_EXCITED:   return {255, 200, 0};
    case CE_SAD:       return {40, 80, 255};
    case CE_ANGRY:     return {255, 20, 0};
    case CE_SURPRISED: return {255, 255, 255};
    case CE_SLEEPY:    return {110, 70, 200};
    case CE_THINK:     return {180, 90, 255};
    case CE_DEAD:      return {130, 130, 130};
    case CE_FOCUS:     return {0, 255, 120};
    default:           return {60, 60, 60};
  }
}

inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
inline uint16_t rgb565(CtrlColor c) { return rgb565(c.r, c.g, c.b); }

// Robot face name -> emotion shown on the controller
inline CtrlEmotion emotionFromFace(const String& faceIn) {
  String f = faceIn;
  if (f.startsWith("talk_")) f = f.substring(5);
  if (f == "love") return CE_LOVE;
  if (f == "excited" || f == "dance") return CE_EXCITED;
  if (f == "sad") return CE_SAD;
  if (f == "angry") return CE_ANGRY;
  if (f == "surprised") return CE_SURPRISED;
  if (f == "sleepy" || f == "rest") return CE_SLEEPY;
  if (f == "confused" || f == "thinking") return CE_THINK;
  if (f == "dead") return CE_DEAD;
  if (f == "walk" || f == "crab" || f == "swim" || f == "worm" || f == "pushup") return CE_FOCUS;
  return CE_HAPPY;   // happy, idle, stand, wave, cute, bow, ...
}

inline const char* emotionName(CtrlEmotion e) {
  static const char* const n[] = {"offline", "happy", "love", "excited", "sad", "angry", "surprised", "sleepy", "thinking", "dead", "focused"};
  return n[e];
}

static const int16_t FACE_LX = 30, FACE_RX = 74, FACE_EY = 34, FACE_MY = 64;

inline void tftThickLine(ST7735_TFT& t, int x0, int y0, int x1, int y1, uint16_t c) {
  t.drawLine(x0, y0, x1, y1, c); t.drawLine(x0, y0 + 1, x1, y1 + 1, c); t.drawLine(x0, y0 + 2, x1, y1 + 2, c);
}
inline void tftHeart(ST7735_TFT& t, int cx, int cy, int s, uint16_t c) {
  t.fillCircle(cx - s / 2, cy - s / 3, s / 2, c);
  t.fillCircle(cx + s / 2, cy - s / 3, s / 2, c);
  t.fillTriangle(cx - s, cy - s / 6, cx + s, cy - s / 6, cx, cy + s, c);
}
inline void tftSmile(ST7735_TFT& t, int w, uint16_t c) {
  tftThickLine(t, 52 - w, FACE_MY - 3, 52 - w / 2, FACE_MY + 1, c);
  tftThickLine(t, 52 - w / 2, FACE_MY + 1, 52 + w / 2, FACE_MY + 1, c);
  tftThickLine(t, 52 + w / 2, FACE_MY + 1, 52 + w, FACE_MY - 3, c);
}
inline void tftFrown(ST7735_TFT& t, int w, uint16_t c) {
  tftThickLine(t, 52 - w, FACE_MY + 3, 52 - w / 2, FACE_MY - 1, c);
  tftThickLine(t, 52 - w / 2, FACE_MY - 1, 52 + w / 2, FACE_MY - 1, c);
  tftThickLine(t, 52 + w / 2, FACE_MY - 1, 52 + w, FACE_MY + 3, c);
}

inline void drawControllerFace(ST7735_TFT& t, CtrlEmotion e, unsigned long now) {
  const uint16_t c = rgb565(emotionColor(e));
  const uint16_t BLACK = 0x0000;
  bool blink = (now % 3400) < 140;
  int look = (int)(4.0f * sinf(now / 450.0f));

  switch (e) {
    case CE_OFFLINE:
      tftThickLine(t, FACE_LX - 11, FACE_EY, FACE_LX + 11, FACE_EY, c);
      tftThickLine(t, FACE_RX - 11, FACE_EY, FACE_RX + 11, FACE_EY, c);
      t.displayText("no robot", 28, 58, 1, c);
      break;
    case CE_HAPPY:
      if (blink) { tftThickLine(t, FACE_LX - 11, FACE_EY, FACE_LX + 11, FACE_EY, c); tftThickLine(t, FACE_RX - 11, FACE_EY, FACE_RX + 11, FACE_EY, c); }
      else { t.fillRoundRect(FACE_LX - 11, FACE_EY - 15, 22, 30, 8, c); t.fillRoundRect(FACE_RX - 11, FACE_EY - 15, 22, 30, 8, c); }
      tftSmile(t, 12, c);
      break;
    case CE_LOVE: {
      int s = ((now % 700) < 350) ? 13 : 11;
      tftHeart(t, FACE_LX, FACE_EY - 2, s, c); tftHeart(t, FACE_RX, FACE_EY - 2, s, c);
      tftSmile(t, 14, c);
      break;
    }
    case CE_EXCITED:
      t.fillRoundRect(FACE_LX - 13 + look, FACE_EY - 17, 26, 34, 10, c); t.fillRoundRect(FACE_RX - 13 + look, FACE_EY - 17, 26, 34, 10, c);
      t.fillCircle(FACE_LX - 4 + look, FACE_EY - 7, 4, BLACK); t.fillCircle(FACE_RX - 4 + look, FACE_EY - 7, 4, BLACK);
      t.fillEllipse(52, FACE_MY + 2, 11, 6, c);
      break;
    case CE_SAD:
      t.fillRoundRect(FACE_LX - 11, FACE_EY - 4, 22, 18, 7, c); t.fillRoundRect(FACE_RX - 11, FACE_EY - 4, 22, 18, 7, c);
      tftThickLine(t, FACE_LX - 12, FACE_EY - 10, FACE_LX + 10, FACE_EY - 18, c);
      tftThickLine(t, FACE_RX - 10, FACE_EY - 18, FACE_RX + 12, FACE_EY - 10, c);
      if ((now / 600) % 2) t.fillCircle(FACE_LX + 9, FACE_EY + 20, 3, rgb565(120, 200, 255));
      tftFrown(t, 10, c);
      break;
    case CE_ANGRY:
      t.fillRoundRect(FACE_LX - 12, FACE_EY - 12, 24, 26, 7, c); t.fillRoundRect(FACE_RX - 12, FACE_EY - 12, 24, 26, 7, c);
      t.fillTriangle(FACE_LX - 13, FACE_EY - 14, FACE_LX + 13, FACE_EY - 14, FACE_LX + 13, FACE_EY, BLACK);   // slanted lids
      t.fillTriangle(FACE_RX - 13, FACE_EY - 14, FACE_RX + 13, FACE_EY - 14, FACE_RX - 13, FACE_EY, BLACK);
      tftThickLine(t, 42, FACE_MY, 62, FACE_MY, c);
      break;
    case CE_SURPRISED:
      t.fillCircle(FACE_LX, FACE_EY, 15, c); t.fillCircle(FACE_RX, FACE_EY, 15, c);
      t.fillCircle(FACE_LX, FACE_EY, 6, BLACK); t.fillCircle(FACE_RX, FACE_EY, 6, BLACK);
      t.drawCircle(52, FACE_MY + 2, 6, c); t.drawCircle(52, FACE_MY + 2, 5, c);
      break;
    case CE_SLEEPY: {
      tftThickLine(t, FACE_LX - 11, FACE_EY + 4, FACE_LX + 11, FACE_EY + 4, c);
      tftThickLine(t, FACE_RX - 11, FACE_EY + 4, FACE_RX + 11, FACE_EY + 4, c);
      int bob = (now / 500) % 3;
      t.displayText("z", 84, 14 - bob * 2, 1, c); t.displayText("Z", 92, 6 - bob * 2, 2, c);
      tftThickLine(t, 46, FACE_MY, 58, FACE_MY, c);
      break;
    }
    case CE_THINK: {
      t.fillRoundRect(FACE_LX - 9 + 4, FACE_EY - 16, 18, 24, 7, c); t.fillRoundRect(FACE_RX - 12 + 4, FACE_EY - 20, 24, 32, 9, c);
      int dots = (now / 400) % 4;
      for (int i = 0; i < dots; i++) t.fillCircle(40 + i * 10, FACE_MY + 2, 3, c);
      break;
    }
    case CE_DEAD:
      for (int k = -1; k <= 1; k++) {
        t.drawLine(FACE_LX - 10, FACE_EY - 10 + k, FACE_LX + 10, FACE_EY + 10 + k, c); t.drawLine(FACE_LX - 10, FACE_EY + 10 + k, FACE_LX + 10, FACE_EY - 10 + k, c);
        t.drawLine(FACE_RX - 10, FACE_EY - 10 + k, FACE_RX + 10, FACE_EY + 10 + k, c); t.drawLine(FACE_RX - 10, FACE_EY + 10 + k, FACE_RX + 10, FACE_EY - 10 + k, c);
      }
      tftThickLine(t, 42, FACE_MY, 62, FACE_MY, c);
      t.fillRoundRect(54, FACE_MY + 2, 8, 9, 3, rgb565(255, 90, 120));   // tongue
      break;
    case CE_FOCUS:
      t.fillRoundRect(FACE_LX - 11 + look, FACE_EY - 8, 22, 16, 6, c); t.fillRoundRect(FACE_RX - 11 + look, FACE_EY - 8, 22, 16, 6, c);
      tftThickLine(t, FACE_LX - 12, FACE_EY - 18, FACE_LX + 10, FACE_EY - 14, c);
      tftThickLine(t, FACE_RX - 10, FACE_EY - 14, FACE_RX + 12, FACE_EY - 18, c);
      tftThickLine(t, 44, FACE_MY, 60, FACE_MY, c);
      break;
  }
}

// Right-hand status column
inline void drawControllerStatus(ST7735_TFT& t, const char* modeName, uint16_t modeColor, bool connected,
                                 int rssi, const String& robotCmd, bool calling, bool alive) {
  const int x = 106;
  t.drawLine(x - 3, 0, x - 3, 79, rgb565(50, 50, 50));
  t.fillRoundRect(x, 2, 53, 16, 4, modeColor);
  t.setTextSize(1);
  t.setTextColor(0x0000);
  t.setCursor(x + (53 - t.textWidth(modeName)) / 2, 6);
  t.print(modeName);

  // signal bars
  const int thresholds[4] = {-85, -72, -60, -50};
  for (int i = 0; i < 4; i++) {
    int h = 4 + i * 4;
    uint16_t c = (connected && rssi > thresholds[i]) ? rgb565(0, 230, 120) : rgb565(60, 60, 60);
    t.fillRect(x + i * 6, 40 - h, 4, h, c);
  }
  t.setTextColor(0xFFFF);
  t.setCursor(x + 27, 30);
  if (connected) t.print(rssi); else t.print("--");

  t.setTextColor(calling ? rgb565(80, 180, 255) : rgb565(200, 200, 200));
  t.setCursor(x, 48);
  String c = calling ? String("COME!") : (robotCmd.length() ? robotCmd : String("idle"));
  if (c.length() > 9) c = c.substring(0, 9);
  t.print(c);

  if (alive) { t.setTextColor(rgb565(255, 160, 0)); t.setCursor(x, 62); t.print("ALIVE"); }
}

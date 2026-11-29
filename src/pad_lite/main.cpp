// ============================================================================
// --- PLAYER 2 PAD: a small Atech board that is only a gamepad for the laptop game ---
// ============================================================================
// Build / upload:   pio run -e pad_lite -t upload
// For the 2-player games in arcade/index.html (Coconut Chaos / Coconut Says).
//
// What is plugged in (Atech 14-port ESP32-S3 board):
//   Port 2   left button          Port 5   right button
//   Port 11  orientation sensor   Port 13  LED grid (3x3)
//   (Ports 3 + 4 hold two distance sensors. They are not used yet.)
//
// It has no screen, speaker, microphone or Wi-Fi link to the robot. It speaks the
// same lines over USB as the big controller (see src/controller_atech/arcade.h):
//   pad -> laptop:   PAD <pitch*10> <roll*10> <shake*100> <gyro> <buttons> -90 0 2
//                    (the last number, 2, tells the game "this is the small board": it becomes player 2)
//   laptop -> pad:   FX hi | FX led <rrggbb> <ms> | FX st <score> <lives>     (other FX lines are ignored)
// ============================================================================

#include <Arduino.h>
#include "config.h"
#include "button.h"
#include "neopixel.h"
#include "i2c_software.h"
#include "icm40608.h"

#define PAD_GRID_PIN_A 39               // port 13, line A (RGB grid)
#define PAD_GRID_PIN_B 38               // port 13, line B (RGBW grid)
#define PAD_HOST_TIMEOUT_MS 3000UL      // no "FX" line for this long = the game is closed
#define PAD_PERIOD_MS 20UL              // 50 PAD lines per second

ButtonModule btnL(ATECH_BTN_L_PIN, ATECH_BTN_L_LED);
ButtonModule btnR(ATECH_BTN_R_PIN, ATECH_BTN_R_LED);
NeoPixelGrid grid(PAD_GRID_PIN_A, PAD_GRID_PIN_B);
SoftwareI2C imuBus(ATECH_IMU_SDA, ATECH_IMU_SCL);
ICM40608 imu(&imuBus);
bool imuOk = false;

float tiltPitch = 0.0f, tiltRoll = 0.0f, shakePeak = 0.0f, gyroPeak = 0.0f;
bool hostSeen = false;
unsigned long hostSeenMs = 0, lastPadMs = 0, lastLedMs = 0, ledUntil = 0;
uint8_t ledR = 0, ledG = 0, ledB = 0;
int lives = 0, score = 0;

bool hostAlive(unsigned long now) { return hostSeen && now - hostSeenMs < PAD_HOST_TIMEOUT_MS; }

void handleLine(char* s, unsigned long now) {
  if (strncmp(s, "FX ", 3) != 0) return;
  if (!hostAlive(now)) Serial.println("[Pad] game connected");
  hostSeen = true; hostSeenMs = now;
  char* a = s + 3;
  if (!strncmp(a, "led ", 4)) {
    unsigned int rgb = 0; int ms = 300;
    if (sscanf(a + 4, "%x %d", &rgb, &ms) >= 1) {
      ledR = (rgb >> 16) & 0xFF; ledG = (rgb >> 8) & 0xFF; ledB = rgb & 0xFF;
      ledUntil = now + (unsigned long)constrain(ms, 20, 5000);
    }
  } else if (!strncmp(a, "st ", 3)) {
    sscanf(a + 3, "%d %d", &score, &lives);
  }
}

void readSerial(unsigned long now) {
  static char line[96];
  static uint8_t len = 0;
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (len > 0) { line[len] = 0; len = 0; handleLine(line, now); }
    } else if (len < sizeof(line) - 1) {
      line[len++] = c;
    } else {
      len = 0;
    }
  }
}

void updateLeds(unsigned long now) {
  if (now < ledUntil) { grid.setAll(ledR, ledG, ledB); grid.show(); return; }
  grid.clear();
  if (!hostAlive(now)) {                 // waiting for the game: slow pink blink in the middle
    if ((now / 500) % 2) grid.setPixelXY(1, 1, 255, 40, 120);
  } else {                               // bottom rows = lives, one dot follows the tilt
    for (int i = 0; i < constrain(lives, 0, 6); i++) grid.setPixelXY(2 - i / 3, i % 3, 255, 30, 60);
    int row = constrain(1 - (int)lroundf(tiltPitch / 15.0f), 0, 2), col = constrain(1 + (int)lroundf(tiltRoll / 15.0f), 0, 2);
    grid.setPixelXY(row, col, 255, 255, 255);
  }
  grid.show();
  btnL.setColor(255, 40, 120);           // pink = player 2
  if (hostAlive(now)) btnR.setColor(0, 255, 60); else btnR.off();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n--- Coconut Player 2 pad ---");
  btnL.begin(); btnR.begin();
  grid.begin(); grid.setBrightness(ATECH_LED_BRIGHTNESS);
  imuBus.begin(100000);
  imuOk = imu.begin();
  Serial.printf("[IMU] %s\n", imuOk ? imu.getChipName() : "orientation sensor NOT found on port 11 (tilt and shake will not work)");
}

void loop() {
  unsigned long now = millis();
  readSerial(now);
  bool l = btnL.isPressed(), r = btnR.isPressed();
  btnL.getGesture(); btnR.getGesture();  // keeps the button driver's timing up to date

  if (imuOk) {
    float p = imu.getPitch(), rl = imu.getRoll();
    if (ATECH_TILT_SWAP_AXES) { float t = p; p = rl; rl = t; }
    tiltPitch += 0.3f * (ATECH_TILT_PITCH_SIGN * p - tiltPitch);
    tiltRoll  += 0.3f * (ATECH_TILT_ROLL_SIGN * rl - tiltRoll);
    float ax = imu.readAccelX(), ay = imu.readAccelY(), az = imu.readAccelZ();
    float shake = fabsf(sqrtf(ax * ax + ay * ay + az * az) - 1.0f);
    float gx = imu.readGyroX(), gy = imu.readGyroY(), gz = imu.readGyroZ();
    float gyro = sqrtf(gx * gx + gy * gy + gz * gz);
    if (shake > shakePeak) shakePeak = shake;
    if (gyro > gyroPeak) gyroPeak = gyro;
  }

  if (now - lastPadMs >= PAD_PERIOD_MS && hostAlive(now)) {    // stay quiet until the game says hello
    lastPadMs = now;
    Serial.printf("PAD %d %d %d %d %d -90 0 2\n", (int)lroundf(tiltPitch * 10.0f), (int)lroundf(tiltRoll * 10.0f),
                  (int)lroundf(shakePeak * 100.0f), (int)lroundf(gyroPeak), (l ? 1 : 0) | (r ? 2 : 0));
    shakePeak = 0.0f; gyroPeak = 0.0f;
  }
  if (now - lastLedMs >= 40) { lastLedMs = now; updateLeds(now); }
  delay(4);
}

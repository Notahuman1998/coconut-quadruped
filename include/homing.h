#ifndef SESAME_HOMING_H
#define SESAME_HOMING_H

// ============================================================================
// --- "COME HERE" Wi-Fi SIGNAL-STRENGTH HOMING ("come") ---
// ============================================================================
// Two possible signal sources, picked automatically:
//
//  1. HANDHELD CONTROLLER (src/controller/main.cpp). It joins the robot's Wi-Fi
//     and sends a UDP packet ~10x per second:
//         "SESAME <session> <active> <rssi>"
//     The robot answers "STATE <session> <state> <rssi> <face> <command> <alive>",
//     so the controller can show the robot's emotion. Controllers can also send:
//         "CTRL <seq> <command>"   run a command once (button press)
//         "DRIVE <command> [%]"    keep a gait running while packets arrive (tilt driving); % = speed, 40..150
//         "LEAN <pitch> <roll>"    puppet mode: body copies the controller's tilt
//
//  2. PHONE on the robot's Wi-Fi. The robot itself measures how strongly it
//     receives the phone (esp_wifi_ap_get_sta_list). The web page polls
//     /api/homing while "come" runs, which keeps that measurement fresh.
//     Used whenever no controller packet has arrived recently.
//
// RSSI only tells the robot HOW FAR the target is, not WHICH DIRECTION. So the
// robot SPIN-SCANS: it stands still, turns in HOMING_SCAN_STEPS steps, measures
// while standing still at each step, turns to the strongest heading and walks a
// few seconds. Then it scans again, until the signal reaches homingArriveRssi.
//
// The robot's body blocks part of the signal from behind, which is what makes
// the scan work. A piece of aluminium foil behind the antenna (toward the tail)
// makes the front/back difference much bigger.
// ============================================================================

#include <Arduino.h>
#include "config.h"
#include "movement-sequences.h"
#include "imu-sensor.h"
#include "timed-command.h"
#include "voice/voice-control.h"
#include "behaviors/puppet-mode.h"

enum HomingState : uint8_t {
  HOMING_IDLE     = 0,
  HOMING_ACTIVE   = 1,  // walking toward the best heading
  HOMING_ARRIVED  = 2,
  HOMING_FAILED   = 3,  // stopped, signal lost, or timed out
  HOMING_SCANNING = 4   // standing / turning to find the strongest direction
};

enum HomingSource : uint8_t { HOMING_SRC_NONE = 0, HOMING_SRC_CONTROLLER = 1, HOMING_SRC_PHONE = 2 };

uint8_t homingState = HOMING_IDLE;
uint8_t homingSource = HOMING_SRC_NONE;
int   homingArriveRssi = HOMING_ARRIVE_RSSI;   // adjustable live from the web page
float homingRssi = -100.0f;                    // smoothed signal (dBm)
String homingLastScanText = "";                // last "[Scan] ..." line for the web page

#ifdef SESAME_SIMULATION

inline void updateHoming() {}
inline void runComeHomeMode() { currentCommand = ""; }
inline bool homingSignalFresh() { return false; }

#else

#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_wifi.h>

WiFiUDP homingUdp;
bool homingUdpStarted = false;

long homingSession = -1;                      // controller session id of the run we last started
unsigned long homingLastPacketMs = 0;         // last valid reading from ANY source
unsigned long homingLastControllerMs = 0;     // last packet from the controller
unsigned long homingLastPhonePollMs = 0;
int homingStationCount = 0;

// Raw-sample accumulator used while standing still during a scan
float homingAccSum = 0.0f;
int homingAccCount = 0;

inline bool homingSignalFresh() {
  return homingLastPacketMs != 0 && (millis() - homingLastPacketMs) < HOMING_SIGNAL_TIMEOUT_MS;
}
inline bool homingControllerFresh() {
  return homingLastControllerMs != 0 && (millis() - homingLastControllerMs) < HOMING_SIGNAL_TIMEOUT_MS;
}

// Feed one raw RSSI reading (dBm) into the filters
inline void homingFeedRssi(int rssi, uint8_t source) {
  if (rssi >= 0 || rssi < -120) return;
  if (!homingSignalFresh()) homingRssi = (float)rssi;        // first reading after a gap seeds the filter
  else homingRssi += HOMING_RSSI_ALPHA * ((float)rssi - homingRssi);
  homingLastPacketMs = millis();
  homingSource = source;
  homingAccSum += (float)rssi;
  homingAccCount++;
}

// Read how strongly the robot's access point hears the connected phone(s)
inline void homingPollPhoneRssi() {
  wifi_sta_list_t list;
  if (esp_wifi_ap_get_sta_list(&list) != ESP_OK) return;
  homingStationCount = list.num;
  if (list.num <= 0) return;
  int best = -127;
  for (int i = 0; i < list.num; i++) if (list.sta[i].rssi > best) best = list.sta[i].rssi;
  homingFeedRssi(best, HOMING_SRC_PHONE);
}

// The face name the robot last asked for (sent to controllers so they can show the emotion)
String homingFaceForController();

// Called from every network pump (main loop, delayWithFace, pressingCheck)
inline void updateHoming() {
  if (!homingUdpStarted) {
    homingUdp.begin(HOMING_UDP_PORT);
    homingUdpStarted = true;
  }

  // 1. Controller packets
  int len;
  while ((len = homingUdp.parsePacket()) > 0) {
    char buf[48];
    int n = homingUdp.read(buf, sizeof(buf) - 1);
    if (n <= 0) continue;
    buf[n] = '\0';

    // ---- controller buttons / tilt ----
    static long lastCtrlSeq = -1;
    long seq = 0;
    char word[24];
    float lp = 0, lr = 0;
    bool handled = true;
    if (sscanf(buf, "CTRL %ld %23s", &seq, word) == 2) {
      homingLastControllerMs = millis();
      if (seq != lastCtrlSeq) {                    // each press is sent a few times; run it once
        lastCtrlSeq = seq;
        runVoiceCommand(String(word), "controller", String(word));
      }
    } else if (sscanf(buf, "DRIVE %23s", word) == 1) {
      homingLastControllerMs = millis();
      int pct = 100;                                           // optional speed: "DRIVE cpg_trot 140"
      if (sscanf(buf, "DRIVE %*s %d", &pct) == 1) { driveSpeedScale = constrain(pct, 40, 150) / 100.0f; driveSpeedSetMs = millis(); }
      String cmd = String(word);
      if (cmd == "cpg_trot" || cmd == "cpg_rev" || cmd == "spin_left" || cmd == "spin_right") {
        if (currentCommand != cmd) { Serial.printf("[Controller] drive %s\n", word); startCommand(cmd, CONTROLLER_DRIVE_TIMEOUT_MS); }
        else { timedCommand = cmd; timedCommandDeadlineMs = millis() + CONTROLLER_DRIVE_TIMEOUT_MS; }
      }
    } else if (sscanf(buf, "LEAN %f %f", &lp, &lr) == 2) {
      homingLastControllerMs = millis();
      puppetTargetPitch = lp;
      puppetTargetRoll = lr;
      if (currentCommand != "puppet") { Serial.println(F("[Controller] puppet stream started")); startCommand("puppet", CONTROLLER_DRIVE_TIMEOUT_MS + 100); }
      else { timedCommand = "puppet"; timedCommandDeadlineMs = millis() + CONTROLLER_DRIVE_TIMEOUT_MS + 100; }
    } else {
      handled = false;
    }
    if (handled) continue;

    long session = 0;
    int active = 0, rssi = 0;
    if (sscanf(buf, "SESAME %ld %d %d", &session, &active, &rssi) != 3) continue;

    homingLastControllerMs = millis();
    homingFeedRssi(rssi, HOMING_SRC_CONTROLLER);

    if (active == 1 && session != homingSession) {
      homingSession = session;                 // new button press -> start a run
      homingState = HOMING_SCANNING;
      currentCommand = "come";
      recordInput();
      exitIdle();
      Serial.printf("[Homing] Controller called (session %ld, RSSI %d dBm)\n", session, rssi);
    } else if (active == 0 && session == homingSession && currentCommand == "come") {
      currentCommand = "";                     // button pressed again -> cancel
      Serial.println(F("[Homing] Cancelled by controller."));
    }

    homingUdp.beginPacket(homingUdp.remoteIP(), homingUdp.remotePort());
    homingUdp.printf("STATE %ld %d %d %s %s %d", homingSession, (int)homingState, (int)lroundf(homingRssi),
                     homingFaceForController().c_str(), currentCommand.length() ? currentCommand.c_str() : "-",
                     aliveModeEnabled ? 1 : 0);
    homingUdp.endPacket();
  }

  // 2. Phone on our access point (only when no controller is talking to us)
  if (!homingControllerFresh() && millis() - homingLastPhonePollMs >= HOMING_PHONE_POLL_MS) {
    homingLastPhonePollMs = millis();
    homingPollPhoneRssi();
  }
}

// Outcome of one walking / turning / sampling segment
enum HomingStep : uint8_t { HOMING_STEP_OK, HOMING_STEP_ARRIVED, HOMING_STEP_ABORT };

// Checks shared by every segment. Returns HOMING_STEP_OK to keep going.
inline HomingStep homingFrameCheck(unsigned long runStartMs) {
  if (!pressingCheck("come", CPG_DT_MS)) return HOMING_STEP_ABORT; // cancelled / new command
  if (!homingSignalFresh()) {
    Serial.println(F("[Homing] Lost the signal -> stopping."));
    return HOMING_STEP_ABORT;
  }
  if (millis() - runStartMs > HOMING_MAX_RUN_MS) {
    Serial.println(F("[Homing] Timed out -> giving up."));
    return HOMING_STEP_ABORT;
  }
  if (homingRssi >= homingArriveRssi) return HOMING_STEP_ARRIVED;
  return HOMING_STEP_OK;
}

// ---- Heading tracking (degrees, counter-clockwise from where the current scan started) ----
float homingYawSign = 1.0f;      // +1 if imuYaw grows when spinning left, -1 if the IMU is mounted the other way
float homingNominalHeading = 0;  // used when there is no IMU (sum of commanded turns)

inline float homingHeading() {
  return imuConnected ? imuYaw * homingYawSign : homingNominalHeading;
}

inline float wrap180(float a) {
  while (a > 180.0f) a -= 360.0f;
  while (a < -180.0f) a += 360.0f;
  return a;
}

// Walk straight forward for HOMING_LEG_MS
inline HomingStep homingWalkLeg(unsigned long runStartMs) {
  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float dir[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  float phase = 0.0f;
  unsigned long legStart = millis();
  setFaceWithMode("walk", FACE_ANIM_LOOP);

  while (millis() - legStart < HOMING_LEG_MS) {
    applyCpgFrame(phase, phi, dir, 34.0f, 48.0f, 0.0f);
    HomingStep r = homingFrameCheck(runStartMs);
    if (r != HOMING_STEP_OK) return r;
    phase += 2.0f * (float)M_PI * 2.0f * (CPG_DT_MS / 1000.0f);
  }
  return HOMING_STEP_OK;
}

// Spin in place by `degrees` (left = counter-clockwise). Gyro-measured if the IMU is
// present, timed otherwise.
inline HomingStep homingTurn(unsigned long runStartMs, float degrees, bool left) {
  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float dirLeft[4]  = {+1.0f, -1.0f, +1.0f, -1.0f}; // same as runSpinLeft()
  const float dirRight[4] = {-1.0f, +1.0f, -1.0f, +1.0f}; // same as runSpinRight()
  const float* dir = left ? dirLeft : dirRight;
  float phase = 0.0f;
  unsigned long turnStart = millis();
  unsigned long limitMs = imuConnected ? HOMING_TURN_TIMEOUT_MS
                                       : (unsigned long)(degrees * HOMING_TURN_MS_PER_DEG);
  float startYaw = imuYaw;
  HomingStep r = HOMING_STEP_OK;

  while (millis() - turnStart < limitMs) {
    if (imuConnected) {
      readImuCalibrated();
      if (fabsf(imuYaw - startYaw) >= degrees) break;
    }
    applyCpgFrame(phase, phi, dir, 36.0f, 48.0f, 0.0f);
    r = homingFrameCheck(runStartMs);
    if (r != HOMING_STEP_OK) break;
    phase += 2.0f * (float)M_PI * 2.2f * (CPG_DT_MS / 1000.0f);
  }
  if (!imuConnected) homingNominalHeading += left ? degrees : -degrees;
  return r;
}

// Stand still, let the body settle, then average the signal.
inline HomingStep homingSampleStill(unsigned long runStartMs, float &avgOut) {
  runStandPose(1);
  unsigned long t0 = millis();
  while (millis() - t0 < HOMING_SCAN_SETTLE_MS) {
    if (imuConnected) readImuCalibrated(); // keep integrating any leftover rotation
    HomingStep r = homingFrameCheck(runStartMs);
    if (r != HOMING_STEP_OK) return r;
  }
  homingAccSum = 0.0f;
  homingAccCount = 0;
  t0 = millis();
  while (millis() - t0 < HOMING_SCAN_SAMPLE_MS) {
    if (imuConnected) readImuCalibrated();
    HomingStep r = homingFrameCheck(runStartMs);
    if (r != HOMING_STEP_OK) return r;
  }
  if (homingAccCount == 0) return HOMING_STEP_ABORT;
  avgOut = homingAccSum / homingAccCount;
  if (avgOut >= homingArriveRssi) return HOMING_STEP_ARRIVED;
  return HOMING_STEP_OK;
}

// Full 360 scan, then turn to face the strongest heading.
inline HomingStep homingScanAndFace(unsigned long runStartMs) {
  homingState = HOMING_SCANNING;
  setFaceWithMode("thinking", FACE_ANIM_LOOP);

  // Zero the gyro while standing still so this scan's headings start at 0
  runStandPose(1);
  if (imuConnected) tareImuGyroBias();
  homingNominalHeading = 0.0f;

  const int N = HOMING_SCAN_STEPS;
  const float stepDeg = 360.0f / N;
  float rssi[HOMING_SCAN_STEPS];
  float heading[HOMING_SCAN_STEPS];

  for (int i = 0; i < N; i++) {
    HomingStep r = homingSampleStill(runStartMs, rssi[i]);
    if (r != HOMING_STEP_OK) return r;
    heading[i] = homingHeading();

    if (i < N - 1) {
      r = homingTurn(runStartMs, stepDeg, true);
      if (r != HOMING_STEP_OK) return r;
      // After the first left turn, learn which way the gyro counts
      if (i == 0 && imuConnected && fabsf(imuYaw) > 10.0f) {
        homingYawSign = (imuYaw > 0.0f) ? 1.0f : -1.0f;
        heading[0] = 0.0f;
      }
    }
  }

  // Smooth with the neighbouring headings (circular) so one lucky reading can't win
  int best = 0, worst = 0;
  float smooth[HOMING_SCAN_STEPS];
  for (int i = 0; i < N; i++) {
    smooth[i] = 0.5f * rssi[i] + 0.25f * rssi[(i + N - 1) % N] + 0.25f * rssi[(i + 1) % N];
    if (smooth[i] > smooth[best]) best = i;
    if (smooth[i] < smooth[worst]) worst = i;
  }
  float contrast = smooth[best] - smooth[worst];

  String line = "";
  for (int i = 0; i < N; i++) {
    line += (i == best) ? " *" : " ";
    line += String((int)lroundf(heading[i])) + ":" + String(rssi[i], 1);
  }
  line += " | best " + String((int)lroundf(heading[best])) + " deg, contrast " + String(contrast, 1) + " dB";
  if (contrast < HOMING_SCAN_MIN_CONTRAST_DB) line += " (direction UNCLEAR)";
  homingLastScanText = line;
  Serial.print(F("[Scan]"));
  Serial.println(line);

  // Turn the shortest way to the best heading
  float delta = wrap180(heading[best] - homingHeading());
  if (fabsf(delta) > 15.0f) {
    HomingStep r = homingTurn(runStartMs, fabsf(delta), delta > 0.0f);
    if (r != HOMING_STEP_OK) return r;
  }
  return HOMING_STEP_OK;
}

inline void runComeHomeMode() {
  unsigned long runStartMs = millis();
  homingState = HOMING_SCANNING;
  homingLastScanText = "";
  HomingStep result = HOMING_STEP_OK;

  // Give the phone source a moment to deliver a first reading
  if (!homingSignalFresh()) {
    unsigned long t0 = millis();
    while (!homingSignalFresh() && millis() - t0 < 600) { updateHoming(); delay(20); }
  }

  if (!homingSignalFresh()) {
    Serial.println(F("[Homing] No signal source (no controller packets, no phone connected) -> cannot home."));
    result = HOMING_STEP_ABORT;
  } else if (homingRssi >= homingArriveRssi) {
    result = HOMING_STEP_ARRIVED; // already next to the target
  } else {
    Serial.printf("[Homing] Starting at %.0f dBm, target %d dBm, source %s, IMU %s\n",
                  homingRssi, homingArriveRssi,
                  homingSource == HOMING_SRC_CONTROLLER ? "controller" : "phone",
                  imuConnected ? "on" : "OFF - timed turns");
    while (result == HOMING_STEP_OK) {
      result = homingScanAndFace(runStartMs);
      if (result != HOMING_STEP_OK) break;
      homingState = HOMING_ACTIVE;
      result = homingWalkLeg(runStartMs);
    }
  }

  if (result == HOMING_STEP_ARRIVED) {
    homingState = HOMING_ARRIVED;
    Serial.printf("[Homing] Arrived (%.0f dBm).\n", homingRssi);
    if (currentCommand == "come") currentCommand = "";
    runStandPose(1);
    setFaceWithMode("happy", FACE_ANIM_LOOP);
  } else {
    homingState = HOMING_FAILED;
    // If another command replaced "come", leave it alone so it can run next.
    if (currentCommand == "come") {
      currentCommand = "";
      runStandPose(1);
    }
  }
}

#endif // SESAME_SIMULATION

#endif // SESAME_HOMING_H

#ifndef SESAME_NETWORK_MANAGER_H
#define SESAME_NETWORK_MANAGER_H

#include <Arduino.h>
#include "config.h"
#include "screen/face-display.h"
#include "servo-controller.h"
#include "movement-sequences.h"
#include "imu-sensor.h"
#include "recorder.h"
#include "homing.h"
#include "timed-command.h"
#include "sensors/mic-inmp441.h"
#include "voice/voice-control.h"
#include "voice/word-recognizer.h"
#include "sensors/sound-commands.h"
#include "behaviors/beat-dance.h"
#include "behaviors/rhythm-echo.h"
#include "behaviors/alive-mode.h"
#include "studio/move-studio.h"

#ifdef SESAME_SIMULATION

// ======================================================================
// --- SIMULATION STUBS FOR NETWORK & TIMING ---
// ======================================================================
inline void initNetwork() {}
inline void updateNetwork() {}

void delayWithFace(unsigned long ms) {
  delay(ms);
}

bool pressingCheck(String cmd, int ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    if (currentCommand != cmd) {
      runStandPose(1);
      return false;
    }
    yield();
  }
  return true;
}

#else

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include "captive-portal.h"

// ======================================================================
// --- WIFI, CAPTIVE PORTAL & HTTP API MANAGER ---
// ======================================================================
WebServer server(80);
DNSServer dnsServer;
#include "studio/studio-api.h"   // /studio page + /api/studio/* (needs `server`)

bool networkConnected = false;
IPAddress networkIP;
String deviceHostname = "sesame-robot";
bool mdnsOk = false;

enum WifiSetupState { WIFI_SETUP_IDLE, WIFI_SETUP_QUEUED, WIFI_SETUP_CONNECTING };
WifiSetupState wifiSetupState = WIFI_SETUP_IDLE;
String wifiSetupSsid = "";
String wifiSetupPass = "";
String wifiSetupError = "";
unsigned long wifiSetupQueuedMs = 0;
unsigned long wifiSetupStartMs = 0;
bool wifiRestoreApOnly = false;

inline String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '\\') out += "\\\\";
    else if (c == '"') out += "\\\"";
    else if ((uint8_t)c < 0x20) {
      char buf[8];
      snprintf(buf, sizeof(buf), "\\u%04x", (uint8_t)c);
      out += buf;
    } else out += c;
  }
  return out;
}

inline bool startMdns() {
  mdnsOk = MDNS.begin(deviceHostname.c_str());
  if (mdnsOk) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS responder started: http://" + deviceHostname + ".local");
  } else {
    Serial.println("Error setting up mDNS responder!");
  }
  return mdnsOk;
}

inline void announceNetwork(const String& ssid) {
  MDNS.end();
  startMdns();
  wifiInfoText = "AP: " + String(AP_SSID) + " (" + WiFi.softAPIP().toString() +
                 ")  |  Network: " + ssid + " (" + networkIP.toString() + ") or " +
                 deviceHostname + ".local  |  ";
}

inline void setApOnlyInfoText() {
  wifiInfoText = "Connect to WiFi: " + String(AP_SSID) + "  |  Pass: " + String(AP_PASS) +
                 "  |  IP: " + WiFi.softAPIP().toString() + "  |  Captive Portal will auto-open!  |  ";
}

inline bool connectToWifi(const String& ssid, const String& pass, uint32_t timeoutMs = 10000) {
  if (ssid.length() == 0) return false;

  Serial.println("Connecting to WiFi network: " + ssid);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(deviceHostname.c_str());
  WiFi.begin(ssid.c_str(), pass.c_str());

  unsigned long start = millis();
  while ((millis() - start) < timeoutMs) {
    wl_status_t st = WiFi.status();
    if (st == WL_CONNECTED) break;
    if ((millis() - start) > 1000 && (st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL)) break;
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi connect failed.");
    WiFi.disconnect();
    return false;
  }

  networkConnected = true;
  networkIP = WiFi.localIP();
  Serial.print("Connected! IP: ");
  Serial.println(networkIP);
  return true;
}

inline void finishWifiSetup(const String& err) {
  wifiSetupError = err;
  wifiSetupPass = "";
  wifiSetupState = WIFI_SETUP_IDLE;
}

inline void updateWifiSetup() {
  if (wifiSetupState == WIFI_SETUP_IDLE) {
    static unsigned long lastCheckMs = 0;
    if (millis() - lastCheckMs >= 5000) {
      lastCheckMs = millis();
      bool live = (WiFi.status() == WL_CONNECTED);
      if (live != networkConnected) {
        networkConnected = live;
        if (live) {
          networkIP = WiFi.localIP();
          announceNetwork(WiFi.SSID());
        } else {
          Serial.println("Station link lost.");
        }
      }
    }
    return;
  }

  if (wifiSetupState == WIFI_SETUP_QUEUED) {
    if (millis() - wifiSetupQueuedMs < WIFI_SETUP_START_DELAY_MS) return;
    Serial.println("Connecting to WiFi network: " + wifiSetupSsid);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setHostname(deviceHostname.c_str());
    WiFi.begin(wifiSetupSsid.c_str(), wifiSetupPass.c_str());
    wifiSetupStartMs = millis();
    wifiSetupState = WIFI_SETUP_CONNECTING;
    return;
  }

  wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED) {
    networkConnected = true;
    networkIP = WiFi.localIP();
    Serial.println("Connected! IP: " + networkIP.toString());
    announceNetwork(wifiSetupSsid);
    showWifiInfoNow();
    finishWifiSetup("");
    return;
  }

  bool terminal = (millis() - wifiSetupStartMs > 1000) &&
                  (st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL);
  if (terminal || (millis() - wifiSetupStartMs) >= WIFI_CONNECT_TIMEOUT_MS) {
    String err = (st == WL_NO_SSID_AVAIL)  ? "Network not found"
               : (st == WL_CONNECT_FAILED) ? "Wrong password or connection rejected"
                                           : "Connection timed out";
    Serial.println("WiFi connect failed: " + err);
    WiFi.disconnect();
    networkConnected = false;
    setApOnlyInfoText();
    finishWifiSetup(err);
  }
}

// --- HTTP Route Handlers ---
// Use WebServer::sendContent_P in 4KB chunks so large PROGMEM pages (>64KB)
// never fail heap allocation and always render cleanly on iOS/Android Captive Portals.
inline void handleRoot() {
  size_t totalLen = strlen_P(index_html);
  server.setContentLength(totalLen);
  server.send(200, "text/html", "");
  const char* ptr = index_html;
  size_t remaining = totalLen;
  while (remaining > 0) {
    size_t chunk = (remaining > 4096) ? 4096 : remaining;
    server.sendContent_P(ptr, chunk);
    ptr += chunk;
    remaining -= chunk;
    yield();
  }
}

inline void handleCommandWeb() {
  if (server.hasArg("pose")) {
    recorderOnUserCommand(server.arg("pose"));
    currentCommand = server.arg("pose");
    recordInput();
    exitIdle();
    server.send(200, "text/plain", "OK");
  } else if (server.hasArg("go")) {
    recorderOnUserCommand(server.arg("go"));
    currentCommand = server.arg("go");
    recordInput();
    exitIdle();
    server.send(200, "text/plain", "OK");
  } else if (server.hasArg("stop")) {
    recorderOnUserCommand("");
    currentCommand = "";
    recordInput();
    server.send(200, "text/plain", "OK");
  } else if (server.hasArg("face")) {
    setFace(server.arg("face"));
    recordInput();
    server.send(200, "text/plain", "OK");
  } else if (server.hasArg("name")) {
    String cmd = server.arg("name");
    recordInput();
    if (cmd == "stop") { recorderOnUserCommand(""); currentCommand = ""; }
    else { recorderOnUserCommand(cmd); exitIdle(); currentCommand = cmd; }
    server.send(200, "text/plain", "OK");
  } else if (server.hasArg("motor") && server.hasArg("value")) {
    int motorNum = server.arg("motor").toInt();
    int servoIdx = servoNameToIndex(server.arg("motor"));
    int angle = server.arg("value").toInt();
    if (motorNum >= 1 && motorNum <= 8 && angle >= 0 && angle <= 180) {
      setServoAngle(motorNum - 1, angle);
      recordInput();
      server.send(200, "text/plain", "OK");
    } else if (servoIdx != -1 && angle >= 0 && angle <= 180) {
      setServoAngle(servoIdx, angle);
      recordInput();
      server.send(200, "text/plain", "OK");
    } else {
      server.send(400, "text/plain", "Invalid motor or angle");
    }
  } else {
    server.send(400, "text/plain", "Bad Args");
  }
}

inline void handleGetSettings() {
  String json = "{";
  json += "\"frameDelay\":" + String(frameDelay) + ",";
  json += "\"walkCycles\":" + String(walkCycles) + ",";
  json += "\"motorCurrentDelay\":" + String(motorCurrentDelay) + ",";
  json += "\"faceFps\":" + String(faceFps);
  json += "}";
  server.send(200, "application/json", json);
}

inline void handleSetSettings() {
  if (server.hasArg("frameDelay")) frameDelay = server.arg("frameDelay").toInt();
  if (server.hasArg("walkCycles")) walkCycles = server.arg("walkCycles").toInt();
  if (server.hasArg("motorCurrentDelay")) motorCurrentDelay = server.arg("motorCurrentDelay").toInt();
  if (server.hasArg("faceFps")) faceFps = (int)max(1L, server.arg("faceFps").toInt());
  server.send(200, "text/plain", "OK");
}

inline void handleGetStatus() {
  String json = "{";
  json += "\"currentCommand\":\"" + currentCommand + "\",";
  json += "\"currentFace\":\"" + currentFaceName + "\",";
  json += "\"networkConnected\":" + String(networkConnected ? "true" : "false") + ",";
  json += "\"apIP\":\"" + WiFi.softAPIP().toString() + "\"";
  if (networkConnected) {
    json += ",\"networkIP\":\"" + networkIP.toString() + "\"";
  }
  json += "}";
  server.send(200, "application/json", json);
}

// Live IMU & PID diagnostic endpoint for the PID Self-Balancing Lab tab
inline void handleApiImu() {
#ifndef SESAME_SIMULATION
  readImuCalibrated();
#endif
  bool anyActive = (currentCommand == "imu_balance" || currentCommand == "imu_3leg" ||
                    currentCommand == "imu_2leg" || currentCommand == "imu_2leg_diy" ||
                    currentCommand == "imu_walk" || currentCommand == "imu_walk_diy" ||
                    currentCommand == "imu_climb" || currentCommand == "imu_rl");
  String json = "{";
  json += "\"connected\":" + String(imuConnected ? "true" : "false") + ",";
  json += "\"active\":" + String(anyActive ? "true" : "false") + ",";
  json += "\"mode\":\"" + currentCommand + "\",";
  json += "\"pitch\":" + String(imuPitch, 1) + ",";
  json += "\"roll\":" + String(imuRoll, 1) + ",";
  json += "\"rawPitch\":" + String(imuRawPitch, 1) + ",";
  json += "\"rawRoll\":" + String(imuRawRoll, 1) + ",";
  json += "\"alpha\":" + String(imuFilterAlpha, 2) + ",";
  json += "\"dlpf\":" + String(imuDlpfMode) + ",";
  json += "\"yaw\":" + String(imuYaw, 1) + ",";
  json += "\"gForce\":" + String(imuGForce, 2) + ",";
  json += "\"tempC\":" + String(imuTempC, 1) + ",";
  json += "\"kp\":" + String(pidKp, 2) + ",";
  json += "\"ki\":" + String(pidKi, 2) + ",";
  json += "\"kd\":" + String(pidKd, 2) + ",";
  json += "\"deadband\":" + String(pidDeadband, 1) + ",";
  json += "\"diyKp\":" + String(diyKp, 2) + ",";
  json += "\"diyKi\":" + String(diyKi, 2) + ",";
  json += "\"diyKd\":" + String(diyKd, 2) + ",";
  json += "\"diyTrim\":" + String(diyTrim, 1) + ",";
  json += "\"walkKp\":" + String(walkDiyKp, 3) + ",";
  json += "\"walkKi\":" + String(walkDiyKi, 3) + ",";
  json += "\"walkKd\":" + String(walkDiyKd, 3) + ",";
  json += "\"walkTrim\":" + String(walkTrim, 2) + ",";
  json += "\"steerSign\":" + String(walkSteerSign, 0) + ",";
  json += "\"leftScale\":" + String(lastLeftScale, 2) + ",";
  json += "\"rightScale\":" + String(lastRightScale, 2) + ",";
  json += "\"rlEp\":" + String(rlEpisode) + ",";
  json += "\"rlAct\":" + String(rlCurrentAction + 1) + ",";
  json += "\"rlBest\":" + String(rlBestAction + 1) + ",";
  json += "\"rlRew\":" + String(rlLastReward, 1) + ",";
  json += "\"tiltDeg\":" + String(imuTiltDeg, 1) + ",";
  json += "\"srReport\":\"" + jsonEscape(srDiagnosticReport) + "\",";
  json += "\"pTerm\":" + String(lastPitchP, 1) + ",";
  json += "\"iTerm\":" + String(lastPitchI, 1) + ",";
  json += "\"dTerm\":" + String(lastPitchD, 1) + ",";
  json += "\"pidOut\":" + String(lastPitchOut, 1);
  json += "}";
  server.send(200, "application/json", json);
}

// Endpoint to calibrate zero level, reset integral windup, or tune Kp/Ki/Kd gains live
inline void handleApiPid() {
  recordInput();
  if (server.hasArg("cal")) {
#ifndef SESAME_SIMULATION
    calibrateImuLevel();
#endif
  }
  if (server.hasArg("reset_i")) {
    pidResetRequested = true;
    lastPitchI = 0.0f;
    imuYaw = 0.0f;
  }
  if (server.hasArg("flip_steer")) {
    walkSteerSign = -walkSteerSign;
  }
  if (server.hasArg("kp")) pidKp = constrain(server.arg("kp").toFloat(), 0.0f, 3.0f);
  if (server.hasArg("ki")) pidKi = constrain(server.arg("ki").toFloat(), 0.0f, 1.0f);
  if (server.hasArg("kd")) pidKd = constrain(server.arg("kd").toFloat(), 0.0f, 2.0f);
  if (server.hasArg("db")) pidDeadband = constrain(server.arg("db").toFloat(), 0.5f, 15.0f);
  if (server.hasArg("diy_kp")) diyKp = constrain(server.arg("diy_kp").toFloat(), 0.0f, 3.0f);
  if (server.hasArg("diy_ki")) diyKi = constrain(server.arg("diy_ki").toFloat(), 0.0f, 1.0f);
  if (server.hasArg("diy_kd")) diyKd = constrain(server.arg("diy_kd").toFloat(), 0.0f, 2.0f);
  if (server.hasArg("diy_trim")) diyTrim = constrain(server.arg("diy_trim").toFloat(), -25.0f, 25.0f);
  if (server.hasArg("walk_kp")) walkDiyKp = constrain(server.arg("walk_kp").toFloat(), 0.0f, 0.25f);
  if (server.hasArg("walk_ki")) walkDiyKi = constrain(server.arg("walk_ki").toFloat(), 0.0f, 0.05f);
  if (server.hasArg("walk_kd")) walkDiyKd = constrain(server.arg("walk_kd").toFloat(), 0.0f, 0.15f);
  if (server.hasArg("walk_trim")) walkTrim = constrain(server.arg("walk_trim").toFloat(), -0.50f, 0.50f);
  if (server.hasArg("alpha")) imuFilterAlpha = constrain(server.arg("alpha").toFloat(), 0.0f, 0.985f);
  if (server.hasArg("dlpf")) {
    uint8_t d = (uint8_t)constrain(server.arg("dlpf").toInt(), 0, 6);
    setImuDlpfMode(d);
  }
  handleApiImu();
}

// 50Hz Smooth Gait Endurance Stress-Test & Crash Counter API
inline void handleApiStressTest() {
  if (server.hasArg("clear")) {
    clearStressTestHistory();
  }
  if (server.hasArg("start")) {
    recorderOnUserCommand("stress_test");
    recordInput();
    exitIdle();
    currentCommand = "stress_test";
  } else if (server.hasArg("stop")) {
    recorderOnUserCommand("");
    recordInput();
    currentCommand = "";
  }
#ifndef SESAME_SIMULATION
  readImuCalibrated();
#endif
  String out = "{";
  out += "\"active\":" + String(currentCommand == "stress_test" ? "true" : "false") + ",";
  out += "\"liveSteps\":" + String(stressLiveSteps) + ",";
  out += "\"liveCycles\":" + String(stressLiveCycles) + ",";
  out += "\"liveSec\":" + String(stressLiveSec) + ",";
  out += "\"lastBootSteps\":" + String(stressLastBootSteps) + ",";
  out += "\"lastBootCycles\":" + String(stressLastBootCycles) + ",";
  out += "\"lastBootSec\":" + String(stressLastBootSec) + ",";
  out += "\"bestSteps\":" + String(stressBestSteps) + ",";
  out += "\"crashes\":" + String(stressCrashCount) + ",";
  out += "\"frameUs\":" + String(stressFrameComputeUs) + ",";
  out += "\"tempC\":" + String(imuTempC, 1) + ",";
  out += "\"resetReason\":\"" + jsonEscape(stressResetReason) + "\"";
  out += "}";
  server.send(200, "application/json", out);
}

// Behavior Macro & Keyframe Recorder API (/api/recorder)
inline void handleApiRecorder() {
  recordInput();
  if (server.hasArg("action")) {
    String act = server.arg("action");
    if (act == "start") {
      if (recPlaying) { recAbortRequested = true; }
      recorderStart();
    } else if (act == "stop_rec") {
      recorderStop();
    } else if (act == "play") {
      if (recRecording) recorderStop();
      recLoop = server.hasArg("loop") && (server.arg("loop") == "1");
      if (recCount > 0) {
        exitIdle();
        currentCommand = "rec_play";
      }
    } else if (act == "stop_play") {
      recAbortRequested = true;
      recStepDeadlineMs = 0;
      currentCommand = "";
    } else if (act == "keyframe") {
      int transMs = server.hasArg("trans") ? server.arg("trans").toInt() : 600;
      int holdMs  = server.hasArg("hold")  ? server.arg("hold").toInt()  : 400;
      recorderAddKeyframe(currentServoAngles, transMs, holdMs);
    } else if (act == "undo") {
      recorderUndo();
    } else if (act == "clear") {
      if (recPlaying) recAbortRequested = true;
      recorderClear();
    }
  }

  String out = "{";
  out += "\"recording\":" + String(recRecording ? "true" : "false") + ",";
  out += "\"playing\":" + String(recPlaying ? "true" : "false") + ",";
  out += "\"loop\":" + String(recLoop ? "true" : "false") + ",";
  out += "\"count\":" + String(recCount) + ",";
  out += "\"playIdx\":" + String(recPlayIdx) + ",";
  out += "\"totalMs\":" + String(recorderTotalMs()) + ",";
  out += "\"steps\":[";
  for (int i = 0; i < recCount; i++) {
    if (i > 0) out += ",";
    const RecStep &s = recSteps[i];
    out += "{\"t\":" + String(s.type) + ",";
    if (s.type == REC_STEP_COMMAND) {
      out += "\"c\":\"" + jsonEscape(String(s.cmd)) + "\",";
      out += "\"d\":" + String(s.durMs);
    } else {
      out += "\"tr\":" + String(s.transMs) + ",";
      out += "\"d\":" + String(s.durMs);
    }
    out += "}";
  }
  out += "]}";
  server.send(200, "application/json", out);
}

// JSON & Query API endpoint for Gemini Live Voice Control & Python scripts
// "Come here" status for the web page. ?start=1 / ?stop=1 toggle it, ?arrive=-50 sets the target.
inline void handleApiHoming() {
  if (server.hasArg("start")) {
    recorderOnUserCommand("come");
    currentCommand = "come";
    recordInput();
    exitIdle();
  } else if (server.hasArg("stop")) {
    if (currentCommand == "come") currentCommand = "";
  }
  if (server.hasArg("arrive")) {
    int v = server.arg("arrive").toInt();
    if (v <= -20 && v >= -90) homingArriveRssi = v;
  }
  bool running = (currentCommand == "come");
  String json = "{";
  json += "\"running\":" + String(running ? "true" : "false") + ",";
  json += "\"state\":" + String((int)(running ? homingState : (homingState == HOMING_ARRIVED || homingState == HOMING_FAILED ? homingState : HOMING_IDLE))) + ",";
  json += "\"rssi\":" + String(homingSignalFresh() ? (int)lroundf(homingRssi) : 0) + ",";
  json += "\"fresh\":" + String(homingSignalFresh() ? "true" : "false") + ",";
  json += "\"source\":\"" + String(homingSource == HOMING_SRC_CONTROLLER ? "controller" : homingSource == HOMING_SRC_PHONE ? "phone" : "none") + "\",";
  json += "\"stations\":" + String(homingStationCount) + ",";
  json += "\"target\":" + String(homingArriveRssi) + ",";
  json += "\"imu\":" + String(imuConnected ? "true" : "false") + ",";
  json += "\"scan\":\"" + jsonEscape(homingLastScanText) + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

// Microphone level + sound-command status. ?enable=0/1 switches sound commands.
inline void handleApiMic() {
  if (server.hasArg("enable")) soundCommandsEnabled = (server.arg("enable") == "1");
  String json = "{";
  json += "\"running\":" + String(micRunning ? "true" : "false") + ",";
  json += "\"signal\":" + String(micHasSignal ? "true" : "false") + ",";
  json += "\"enabled\":" + String(soundCommandsEnabled ? "true" : "false") + ",";
  json += "\"level\":" + String(micLevelDb, 1) + ",";
  json += "\"floor\":" + String(micFloorDb, 1) + ",";
  json += "\"threshold\":" + String(max((float)micBurstDb, (float)micBurstMinLevelDb - (float)micFloorDb), 1) + ",";
  json += "\"bursts\":" + String(micBurstCount) + ",";
  json += "\"listening\":" + String((currentCommand == "" && (millis() - lastActivityMs) >= SOUND_SETTLE_AFTER_MOVE_MS) ? "true" : "false") + ",";
  json += "\"lastCommand\":\"" + jsonEscape(soundLastCommand) + "\",";
  json += "\"lastCount\":" + String(soundLastBurstCount) + ",";
  json += "\"lastAgoMs\":" + String(soundLastTriggerMs ? (millis() - soundLastTriggerMs) : 0) + ",";
  json += "\"map\":{\"2\":\"" SOUND_CMD_2_BURSTS "\",\"3\":\"" SOUND_CMD_3_BURSTS "\",\"4\":\"" SOUND_CMD_4_BURSTS "\",\"5\":\"" SOUND_CMD_5_BURSTS "\"}";
  json += "}";
  server.send(200, "application/json", json);
}

// Text from the phone (keyboard dictation or typing): /api/say?text=hey coconut
String homingFaceForController() { return requestedFaceName.length() ? requestedFaceName : String("idle"); }

inline void handleApiSay() {
  String text = server.arg("text");
  text.trim();
  if (text.length() == 0) { server.send(400, "application/json", "{\"error\":\"missing text\"}"); return; }
  String cmd = handleSpokenText(text, "phone");
  String json = "{\"heard\":\"" + jsonEscape(text) + "\",\"command\":\"" + jsonEscape(cmd) + "\",\"ok\":" + String(cmd.length() ? "true" : "false") + "}";
  server.send(200, "application/json", json);
}

// Taught words on the robot mic. ?teach=N  ?clear=N  ?set=N&name=..&cmd=..  ?strict=46  ?enable=0/1
inline void handleApiVoice() {
  if (server.hasArg("teach")) wordTeach(server.arg("teach").toInt());
  if (server.hasArg("clear")) wordClear(server.arg("clear").toInt());
  if (server.hasArg("strict")) setWordAcceptDistance(server.arg("strict").toFloat());
  if (server.hasArg("enable")) wordRecognizerEnabled = (server.arg("enable") == "1");
  if (server.hasArg("set")) {
    int i = server.arg("set").toInt();
    if (i >= 0 && i < WR_SLOTS) {
      if (server.hasArg("name")) { String n = server.arg("name"); n.trim(); strlcpy(wordSlots[i].name, n.c_str(), sizeof(wordSlots[i].name)); }
      if (server.hasArg("cmd"))  { String c = server.arg("cmd");  c.trim(); strlcpy(wordSlots[i].cmd, c.c_str(), sizeof(wordSlots[i].cmd)); }
      wordSaveSlotsSoon();
    }
  }
  int evtSlot = wordEventSlot;
  uint8_t evtType = wordEventType;
  String json = "{";
  json += "\"ready\":" + String(wordRecognizerReady ? "true" : "false") + ",";
  json += "\"enabled\":" + String(wordRecognizerEnabled ? "true" : "false") + ",";
  json += "\"mic\":" + String(micHasSignal ? "true" : "false") + ",";
  json += "\"listening\":" + String(((millis() - lastActivityMs) >= SOUND_SETTLE_AFTER_MOVE_MS) ? "true" : "false") + ",";
  json += "\"inSpeech\":" + String(wordInSpeech() ? "true" : "false") + ",";
  json += "\"level\":" + String(micLevelDb, 0) + ",";
  json += "\"teach\":" + String(wordTeachSlot()) + ",";
  json += "\"strict\":" + String(wordAcceptDistance(), 0) + ",";
  json += "\"evt\":{\"seq\":" + String((unsigned long)wordEventSeq) + ",\"type\":" + String((int)evtType) + ",\"slot\":" + String(evtSlot);
  json += ",\"dist\":" + String((float)wordEventDist, 1) + ",\"second\":" + String((float)wordEventSecond, 1);
  json += ",\"ok\":" + String(wordEventAccepted ? "true" : "false") + ",\"agoMs\":" + String(wordEventMs ? (millis() - wordEventMs) : 0) + "},";
  json += "\"last\":{\"heard\":\"" + jsonEscape(voiceLastHeard) + "\",\"command\":\"" + jsonEscape(voiceLastCommand) + "\",\"source\":\"" + jsonEscape(voiceLastSource) + "\",\"agoMs\":" + String(voiceLastMs ? (millis() - voiceLastMs) : 0) + "},";
  json += "\"slots\":[";
  for (int i = 0; i < WR_SLOTS; i++) {
    if (i) json += ",";
    json += "{\"name\":\"" + jsonEscape(String(wordSlots[i].name)) + "\",\"cmd\":\"" + jsonEscape(String(wordSlots[i].cmd)) + "\",\"n\":" + String(wordTemplateCount(i)) + "}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

// Alive mode / beat dance / rhythm echo status. ?alive=0/1
inline void handleApiBrain() {
  if (server.hasArg("alive")) { aliveModeEnabled = (server.arg("alive") == "1"); recordInput(); }
  String json = "{";
  json += "\"alive\":" + String(aliveModeEnabled ? "true" : "false") + ",";
  json += "\"mood\":\"" + jsonEscape(aliveMood) + "\",";
  json += "\"command\":\"" + jsonEscape(currentCommand) + "\",";
  json += "\"beat\":{\"status\":\"" + jsonEscape(beatStatus) + "\",\"bpm\":" + String(beatBpm, 0) + ",\"conf\":" + String(beatConfidence, 1) + "},";
  json += "\"echo\":{\"status\":\"" + jsonEscape(echoStatus) + "\",\"count\":" + String(echoLastCount) + "}";
  json += "}";
  server.send(200, "application/json", json);
}

inline void handleApiCommand() {
  if (server.method() != HTTP_POST) {
    server.send(405, "application/json", "{\"error\":\"Method not allowed\"}");
    return;
  }

  String body = server.arg("plain");
  Serial.println("API Command received:");
  Serial.println(body);

  int faceOnlyStart = body.indexOf("\"face\":\"");
  if (faceOnlyStart == -1) {
    faceOnlyStart = body.indexOf("\"face\": \"");
  }

  bool faceOnly = (faceOnlyStart > 0 && body.indexOf("\"command\":") == -1 && body.indexOf("\"command\": ") == -1);
  String command = "";
  String face = "";

  if (faceOnlyStart > 0) {
    faceOnlyStart = body.indexOf("\"", faceOnlyStart + 6) + 1;
    int faceEnd = body.indexOf("\"", faceOnlyStart);
    if (faceEnd > faceOnlyStart) {
      face = body.substring(faceOnlyStart, faceEnd);
      Serial.print("Parsed face: ");
      Serial.println(face);
    }
  }

  if (!faceOnly) {
    int cmdStart = body.indexOf("\"command\":\"");
    if (cmdStart == -1) {
      cmdStart = body.indexOf("\"command\": \"");
    }
    if (cmdStart == -1) {
      server.send(400, "application/json", "{\"error\":\"Missing command field\"}");
      return;
    }
    cmdStart = body.indexOf("\"", cmdStart + 10) + 1;
    int cmdEnd = body.indexOf("\"", cmdStart);
    if (cmdEnd <= cmdStart) {
      server.send(400, "application/json", "{\"error\":\"Invalid command format\"}");
      return;
    }
    command = body.substring(cmdStart, cmdEnd);
    Serial.print("Parsed command: ");
    Serial.println(command);
  }

  if (face.length() > 0) {
    setFace(face);
  }

  if (faceOnly) {
    recordInput();
    server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Face updated\"}");
    return;
  }

  if (command == "stop") {
    recorderOnUserCommand("");
    currentCommand = "";
    recordInput();
    server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Command stopped\"}");
  } else {
    recorderOnUserCommand(command);
    currentCommand = command;
    recordInput();
    exitIdle();
    server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Command executed\"}");
  }
}

inline void handleWifiScan() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) {
    server.send(200, "application/json", "{\"scanning\":true}");
    return;
  }
  if (n < 0) {
    if (wifiSetupState != WIFI_SETUP_IDLE) {
      server.send(200, "application/json", "{\"scanning\":true}");
      return;
    }
    if (WiFi.getMode() == WIFI_AP) {
      WiFi.mode(WIFI_AP_STA);
      wifiRestoreApOnly = true;
    }
    WiFi.scanNetworks(true);
    server.send(200, "application/json", "{\"scanning\":true}");
    return;
  }

  String json = "[";
  json.reserve(n * 64 + 2);
  for (int i = 0; i < n; i++) {
    if (i > 0) json += ",";
    json += "{\"ssid\":\"" + jsonEscape(WiFi.SSID(i)) + "\",";
    json += "\"rssi\":" + String(WiFi.RSSI(i)) + ",";
    json += "\"secure\":" + String(WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "false" : "true") + "}";
  }
  json += "]";
  WiFi.scanDelete();
  if (wifiRestoreApOnly && wifiSetupState == WIFI_SETUP_IDLE && WiFi.status() != WL_CONNECTED) {
    WiFi.mode(WIFI_AP);
  }
  wifiRestoreApOnly = false;
  server.send(200, "application/json", json);
}

inline void handleWifiConnect() {
  if (server.method() != HTTP_POST) {
    server.send(405, "application/json", "{\"success\":false,\"error\":\"Method not allowed\"}");
    return;
  }
  String ssid = server.arg("ssid");
  if (ssid.length() == 0) {
    server.send(400, "application/json", "{\"success\":false,\"error\":\"SSID required\"}");
    return;
  }
  if (wifiSetupState != WIFI_SETUP_IDLE) {
    server.send(409, "application/json", "{\"success\":false,\"error\":\"Connection attempt already in progress\"}");
    return;
  }

  wifiSetupSsid = ssid;
  wifiSetupPass = server.arg("password");
  wifiSetupError = "";
  wifiSetupQueuedMs = millis();
  wifiSetupState = WIFI_SETUP_QUEUED;
  wifiRestoreApOnly = false;
  server.send(200, "application/json", "{\"success\":true,\"pending\":true}");
}

inline void handleWifiStatus() {
  bool connected = (WiFi.status() == WL_CONNECTED);
  String json = "{\"connected\":" + String(connected ? "true" : "false");
  json += ",\"connecting\":" + String(wifiSetupState != WIFI_SETUP_IDLE ? "true" : "false");
  if (wifiSetupError.length() > 0) {
    json += ",\"lastError\":\"" + jsonEscape(wifiSetupError) + "\"";
  }
  if (connected) {
    json += ",\"ssid\":\"" + jsonEscape(WiFi.SSID()) + "\"";
    json += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
    json += ",\"host\":\"" + deviceHostname + ".local\"";
    json += ",\"mdns\":" + String(mdnsOk ? "true" : "false");
    json += ",\"rssi\":" + String(WiFi.RSSI());
  }
  json += "}";
  server.send(200, "application/json", json);
}

inline void handleNotFound() {
  String uri = server.uri();
  if (uri.startsWith("/api/")) {
    server.send(404, "application/json", "{\"error\":\"Not found\"}");
    return;
  }
  if (uri == "/favicon.ico" || uri == "/apple-touch-icon.png" || uri == "/apple-touch-icon-precomposed.png") {
    server.send(204, "text/plain", "");
    return;
  }
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

// ======================================================================
// --- WIRELESS OTA FIRMWARE UPDATE (ARDUINO-OTA + WEB BROWSER .BIN) ---
// ======================================================================
inline void initOta() {
  ArduinoOTA.setHostname("sesame-robot");

  ArduinoOTA.onStart([]() {
    currentCommand = "";
    relaxServos(); // Cut servo power so motors stay quiet & cool during flash write
    Serial.println("\n[OTA] Wireless firmware update started...");
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    static unsigned int lastPct = 999;
    unsigned int pct = (progress * 100U) / (total ? total : 1U);
    if (pct != lastPct && (pct % 10 == 0)) {
      lastPct = pct;
      Serial.printf("[OTA] Progress: %u%%\n", pct);
    }
  });

  ArduinoOTA.onEnd([]() {
    Serial.println("\n[OTA] Update complete! Rebooting...");
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("\n[OTA] Error[%u]\n", error);
  });

  ArduinoOTA.begin();
  Serial.println("[OTA] Ready! Upload via PlatformIO (192.168.4.1 / sesame-robot.local) or Web UI Settings tab.");
}

inline void handleOtaComplete() {
  server.sendHeader("Connection", "close");
  if (Update.hasError()) {
    server.send(500, "application/json", "{\"ok\":false,\"error\":\"Flash write failed\"}");
  } else {
    server.send(200, "application/json", "{\"ok\":true}");
    delay(350);
    ESP.restart();
  }
}

inline void handleOtaUpload() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    recordInput();
    currentCommand = "";
    relaxServos(); // Cut servo power during flash update
    Serial.printf("[WebOTA] Receiving firmware: %s\n", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (Update.end(true)) {
      Serial.printf("[WebOTA] Success (%u bytes)! Rebooting...\n", upload.totalSize);
    } else {
      Update.printError(Serial);
    }
  }
}

inline void initNetwork() {
  WiFi.mode(WIFI_AP);
  // Throttle WiFi TX power to 8.5dBm (from 15/19.5dBm) to cut RF heat & keep the XIAO 3.3V LDO cool!
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP(AP_SSID, AP_PASS);
  IPAddress myIP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(myIP);

  dnsServer.start(DNS_PORT, "*", myIP);
  Serial.println("DNS Captive Portal started");

  if (ENABLE_NETWORK_MODE && strlen(NETWORK_SSID) > 0) {
    if (connectToWifi(NETWORK_SSID, NETWORK_PASS, 10000)) {
      announceNetwork(NETWORK_SSID);
    } else {
      WiFi.mode(WIFI_AP);
      setApOnlyInfoText();
    }
  } else {
    setApOnlyInfoText();
  }

  server.on("/", handleRoot);
  server.on("/cmd", handleCommandWeb);
  server.on("/getSettings", handleGetSettings);
  server.on("/setSettings", handleSetSettings);
  server.on("/api/status", handleGetStatus);
  server.on("/api/imu", handleApiImu);
  server.on("/api/pid", handleApiPid);
  server.on("/api/stresstest", handleApiStressTest);
  server.on("/api/recorder", handleApiRecorder);
  server.on("/api/command", handleApiCommand);
  server.on("/api/homing", handleApiHoming);
  server.on("/api/mic", handleApiMic);
  server.on("/api/say", handleApiSay);
  server.on("/api/voice", handleApiVoice);
  server.on("/api/brain", handleApiBrain);
  server.on("/api/wifi/scan", handleWifiScan);
  server.on("/api/wifi/connect", handleWifiConnect);
  server.on("/api/wifi/status", handleWifiStatus);
  server.on("/api/ota", HTTP_POST, handleOtaComplete, handleOtaUpload);
  registerStudioRoutes();             // beginner Studio: custom moves + controller mapping
  server.onNotFound(handleNotFound);

  server.begin();
  initOta();
  Serial.println("HTTP Server started.");
}

inline void updateNetwork() {
  server.handleClient();
  dnsServer.processNextRequest();
  ArduinoOTA.handle();
  updateWifiSetup();
  updateHoming();
}

void delayWithFace(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    updateAnimatedFace();
    server.handleClient();
    dnsServer.processNextRequest();
    ArduinoOTA.handle();
    updateHoming();
    updateStadiaPad();
    pollSerialStop();
    delay(5);
  }
}

bool pressingCheck(String cmd, int ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    server.handleClient();
    dnsServer.processNextRequest();
    ArduinoOTA.handle();
    updateHoming();
    updateStadiaPad();
    updateAnimatedFace();
    if (recPlaying && recStepDeadlineMs > 0 && (long)(millis() - recStepDeadlineMs) >= 0) {
      currentCommand = REC_STEP_DONE;
      return false;
    }
    checkTimedCommand();   // voice / alive commands with a time limit stop here
    pollSerialStop();      // typing "stop" in the serial monitor halts a running gait
    updateFallRecovery();  // fell over mid-gait -> switches the command to "imu_recover"
    if (currentCommand != cmd) {
      runStandPose(1);
      return false;
    }
    delay(4); // Let CPU enter low-power WAITI sleep instead of 100% busy-spinning with yield()!
  }
  return true;
}

#endif // SESAME_SIMULATION

#endif // SESAME_NETWORK_MANAGER_H

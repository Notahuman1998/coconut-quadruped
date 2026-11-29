#ifndef SESAME_STADIA_BLE_H
#define SESAME_STADIA_BLE_H

// ============================================================================
// --- STADIA CONTROLLER -> ROBOT, STRAIGHT OVER BLUETOOTH (no phone, no laptop) ---
// ============================================================================
// The robot's XIAO ESP32-S3 acts as the "computer" the controller pairs with.
// It uses Bluetooth Low Energy (BLE). The controller must be in Bluetooth mode
// (the firmware Google offered after Stadia closed).
//
//   Pair (first time):  hold the Stadia button + Y for 2 s, the light flashes.
//                       The robot finds it, pairs and remembers it.
//   Later:              just press the Stadia button. It reconnects by itself.
//
// How it works
//   1. A small background task scans for a device whose name starts with "Stadia"
//      (or any BLE gamepad), connects, pairs ("bonding") and subscribes to its
//      HID input reports (GATT characteristic 0x2A4D).
//   2. Every time a button or stick changes, the controller sends one report
//      (about 9 bytes, layout below). The task copies it into a buffer.
//   3. updateStadiaPad() runs in the main loop AND inside every move (same place
//      the Atech controller is handled), reads the buffer and runs commands.
//
// Report layout (from the Stadia USB report; BLE may or may not add the report ID
// 0x03 in front, so it is detected from the first report with the D-pad at rest):
//   [0] D-pad hat: 0 up, 1 up-right, 2 right ... 7 up-left, 8 = not pressed
//   [1] 0x80 R3, 0x40 Options, 0x20 Menu, 0x10 Stadia, 0x02 Assistant, 0x01 Capture
//   [2] 0x40 A, 0x20 B, 0x10 X, 0x08 Y, 0x04 L1, 0x02 R1, 0x01 L3
//   [3] left X  [4] left Y  [5] right X  [6] right Y   (0..255, 128 = centre, 0 = up)
//   [7] L2 trigger  [8] R2 trigger (0..255)
// If a button does the wrong thing, type "pad raw" in the serial monitor, press it,
// and check which byte/bit changes.
//
// Button -> command: editable on the /studio page (Controller tab), saved in flash.
// Serial:  pad (status) | pad raw (print every report) | pad debug (print every Bluetooth
//          device heard) | pad forget (delete the pairing)
// Settings: config.h section 9b. Default button map: PAD_DEFAULT_CMDS in studio/move-studio.h.
// ============================================================================

#include <Arduino.h>
#include "../config.h"
#include "../studio/move-studio.h"

#if STADIA_PAD_ENABLED && !defined(SESAME_SIMULATION)
#include <NimBLEDevice.h>

// ---- where each button lives in the report ----
// Same order as PAD_BUTTON_NAMES in studio/move-studio.h. WHAT each button does is not here:
// it is the editable map padCmd[] (default PAD_DEFAULT_CMDS, changed from the /studio page).
// mask 0 = analog trigger (byte 7 = L2, byte 8 = R2): counts as pressed past half way.
struct StadiaButton { uint8_t byteIdx; uint8_t mask; };
static const StadiaButton STADIA_BUTTONS[PAD_BUTTON_COUNT] = {
  {2, 0x40},  // A
  {2, 0x20},  // B
  {2, 0x10},  // X
  {2, 0x08},  // Y
  {2, 0x04},  // L1
  {2, 0x02},  // R1
  {7, 0},     // L2 (trigger)
  {8, 0},     // R2 (trigger)
  {2, 0x01},  // L3 (press the left stick)
  {1, 0x80},  // R3 (press the right stick)
  {1, 0x20},  // Menu
  {1, 0x40},  // Options
  {1, 0x02},  // Assistant
  {1, 0x01},  // Capture
  {1, 0x10},  // Stadia
};
inline bool stadiaPressed(const uint8_t* r, int i) {
  const StadiaButton& b = STADIA_BUTTONS[i];
  return b.mask ? (r[b.byteIdx] & b.mask) != 0 : r[b.byteIdx] > 150;
}

// ---- shared between the Bluetooth task and the main loop ----
static portMUX_TYPE stadiaMux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t stadiaRaw[20];
static size_t stadiaRawLen = 0;
static volatile uint32_t stadiaSeq = 0;
static volatile bool stadiaConnected = false;
static volatile bool stadiaFound = false;
static NimBLEAddress stadiaAddr;
static String stadiaName = "";
static bool stadiaPrintRaw = false;
static bool stadiaPrintAdv = false;           // "pad debug": print every Bluetooth device the robot hears
static int stadiaOffset = -1;                 // 0 or 1 (report ID in front); -1 = not known yet
static NimBLEClient* stadiaClient = nullptr;

static void stadiaOnReport(NimBLERemoteCharacteristic*, uint8_t* data, size_t len, bool) {
  if (len < 9 || len > sizeof(stadiaRaw)) return;       // not the gamepad report
  portENTER_CRITICAL(&stadiaMux);
  memcpy(stadiaRaw, data, len);
  stadiaRawLen = len;
  stadiaSeq = stadiaSeq + 1;
  portEXIT_CRITICAL(&stadiaMux);
}

// Who counts as "our controller"? Pairing mode and reconnecting look different on the radio:
//   - Pairing mode (Stadia + Y): normal advertising WITH the name "Stadia..." -> easy.
//   - Switched on again after pairing: a bonded controller often sends DIRECTED advertising,
//     a short "robot, it's me" packet aimed at the robot's address. It has NO name and no
//     service list, so a name check never matches it. That was the reconnect bug.
// So we also accept: directed advertising aimed at us, and any address we have a bond with.
class StadiaScanCb : public NimBLEAdvertisedDeviceCallbacks {
  void onResult(NimBLEAdvertisedDevice* d) override {
    if (stadiaFound) return;
    std::string name = d->getName();
    uint8_t type = d->getAdvType();
    bool isStadia = name.rfind("Stadia", 0) == 0;
    bool isGamepad = d->isAdvertisingService(NimBLEUUID((uint16_t)0x1812)) &&
                     d->haveAppearance() && d->getAppearance() == 0x03C4;   // 0x03C4 = "gamepad"
    bool directed = type == BLE_HCI_ADV_TYPE_ADV_DIRECT_IND_HD || type == BLE_HCI_ADV_TYPE_ADV_DIRECT_IND_LD;
    bool bonded = NimBLEDevice::isBonded(d->getAddress());
    if (stadiaPrintAdv)
      Serial.printf("[Stadia] heard %s \"%s\" %d dBm adv-type %d%s%s\n", d->getAddress().toString().c_str(),
                    name.c_str(), d->getRSSI(), type, directed ? " DIRECTED" : "", bonded ? " BONDED" : "");
    if (directed && NimBLEDevice::getNumBonds() == 0) directed = false;   // no keys left: it can't be for us
    if (!isStadia && !isGamepad && !directed && !bonded) return;
    stadiaAddr = d->getAddress();
    stadiaName = name.length() ? String(name.c_str()) : String(directed ? "(reconnecting)" : "(bonded)");
    stadiaFound = true;
    NimBLEDevice::getScan()->stop();
  }
};

class StadiaClientCb : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient*) override {
    stadiaConnected = false;
    Serial.println(F("[Stadia] Disconnected. Press the Stadia button to reconnect."));
  }
};

// Wait up to ms for the link to become encrypted. false = timed out or the link dropped.
static bool stadiaWaitEncrypted(uint32_t ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms) {
    if (!stadiaClient->isConnected()) return false;
    if (stadiaClient->getConnInfo().isEncrypted()) return true;
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  return false;
}

// Connect + pair + subscribe. Runs in the Bluetooth task (it can take a few seconds).
static bool stadiaConnect() {
  Serial.printf("[Stadia] Found \"%s\" (%s), connecting...\n", stadiaName.c_str(), stadiaAddr.toString().c_str());
  if (!stadiaClient) {
    stadiaClient = NimBLEDevice::createClient();
    stadiaClient->setClientCallbacks(new StadiaClientCb(), true);
    stadiaClient->setConnectTimeout(6);
  }
  stadiaClient->setConnectTimeout(6);
  if (!stadiaClient->isConnected() && !stadiaClient->connect(stadiaAddr)) { Serial.println(F("[Stadia] Connect failed, scanning again.")); return false; }
  // Encryption ("secure connection"). Gamepads usually start it themselves right after
  // connecting, and the Bluetooth stack answers automatically. NimBLE's secureConnection()
  // waits FOREVER for the result: if the controller's answer came first, the wait never ended
  // and the whole Stadia task froze (no reconnect, "pad forget" did nothing). So instead we
  // watch the link for a few seconds, and only nudge it ourselves if nothing happens.
  if (!stadiaWaitEncrypted(1500)) {
    if (stadiaClient->isConnected()) NimBLEDevice::startSecurity(stadiaClient->getConnId());
    if (!stadiaWaitEncrypted(6000)) {
      Serial.println(F("[Stadia] Pairing failed. The controller may remember an OLD pairing:"));
      Serial.println(F("         hold Stadia + Y for 2 s to pair it fresh (type \"pad forget\" first if needed)."));
      if (stadiaClient->isConnected()) stadiaClient->disconnect();
      return false;
    }
  }
  Serial.println(F("[Stadia] Link encrypted (paired)."));

  NimBLERemoteService* hid = stadiaClient->getService(NimBLEUUID((uint16_t)0x1812));
  if (!hid) { Serial.println(F("[Stadia] No HID service.")); stadiaClient->disconnect(); return false; }
  int subscribed = 0;
  std::vector<NimBLERemoteCharacteristic*>* chars = hid->getCharacteristics(true);
  for (NimBLERemoteCharacteristic* c : *chars) {
    if (c->getUUID() == NimBLEUUID((uint16_t)0x2A4D) && c->canNotify() && c->subscribe(true, stadiaOnReport, true)) subscribed++;
  }
  if (subscribed == 0) { Serial.println(F("[Stadia] Could not subscribe to its reports.")); stadiaClient->disconnect(); return false; }
  stadiaConnected = true;
  Serial.printf("[Stadia] Connected! (%d report streams)\n", subscribed);
  return true;
}

// Plan B for reconnecting: call the bonded controller by its saved address. If it is on
// and advertising in any way, the connection forms even if the scan did not recognise it.
static bool stadiaCallBonded() {
  int bonds = NimBLEDevice::getNumBonds();
  for (int i = 0; i < bonds; i++) {
    NimBLEAddress a = NimBLEDevice::getBondedAddress(i);
    if (!stadiaClient) {
      stadiaClient = NimBLEDevice::createClient();
      stadiaClient->setClientCallbacks(new StadiaClientCb(), true);
    }
    stadiaClient->setConnectTimeout(2);                        // short: the controller may simply be off
    if (stadiaClient->connect(a)) {                            // it answered: stay connected, pair + subscribe next
      stadiaAddr = a;
      stadiaName = "(bonded)";
      return true;
    }
  }
  return false;
}

static void stadiaTask(void*) {
  NimBLEScan* scan = NimBLEDevice::getScan();
  // "true" = report EVERY advertisement, also from devices already heard. With the default
  // (false) a device was reported only once per scan: if the controller was first heard while NOT
  // in pairing mode (no name -> ignored), it was never looked at again, even after Stadia + Y.
  scan->setAdvertisedDeviceCallbacks(new StadiaScanCb(), true);
  scan->setActiveScan(true);
  scan->setInterval(160);       // scan 25% of the time, so the robot's Wi-Fi keeps working well
  scan->setWindow(40);
  unsigned long lastCallMs = 0;
  for (;;) {
    if (stadiaConnected && stadiaClient && stadiaClient->isConnected()) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }
    stadiaConnected = false;
    if (stadiaFound) {
      stadiaFound = false;
      if (!stadiaConnect()) vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }
    // Every 4 s, if we know a controller (bonded), stop scanning and call it directly (2 s max)
    if (NimBLEDevice::getNumBonds() > 0 && millis() - lastCallMs > 4000) {
      lastCallMs = millis();
      if (scan->isScanning()) scan->stop();
      if (stadiaCallBonded()) { stadiaFound = true; continue; }
    }
    if (!scan->isScanning()) {                                 // scan in 10 s rounds, forgetting old results
      scan->clearResults();                                    // (keeps memory small, starts fresh)
      scan->start(10, nullptr, false);
    }
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

inline void initStadiaPad() {
  NimBLEDevice::init(ROBOT_NAME);
  NimBLEDevice::setSecurityAuth(true, false, true);         // bond (remember it), no PIN, secure connection
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
  xTaskCreatePinnedToCore(stadiaTask, "stadia", 6144, nullptr, 1, nullptr, 0);
  Serial.println(F("[Stadia] Bluetooth on. Pair: hold the Stadia button + Y for 2 s."));
}

// ---- the main-loop side: report -> robot commands ----
static const char* stadiaDriveCmd = nullptr;   // the walking command the left stick started
static bool stadiaLeaning = false;

static bool stadiaIsDrive(const String& c) { return c == "cpg_trot" || c == "cpg_rev" || c == "spin_left" || c == "spin_right"; }

static void stadiaRun(const char* cmd, const char* button) {
  studioLastPadButton = button;               // shown live on the /studio page
  studioLastPadMs = millis();
  Serial.printf("[Stadia] %s -> %s\n", button, cmd);
  if (strcmp(cmd, "none") == 0) return;       // button left empty on purpose
  stadiaDriveCmd = nullptr;
  runVoiceCommand(String(cmd), "stadia", String(button));
}

void updateStadiaPad() {
  static uint32_t lastSeq = 0;
  static uint8_t r[9];                      // the report, without the report ID
  static uint8_t prev[9] = {8, 0, 0, 128, 128, 128, 128, 0, 0};
  static bool havePad = false;
  static unsigned long lastDriveMs = 0;

  if (!stadiaConnected) {
    if (havePad) {                          // lost it: stop walking / leaning
      havePad = false;
      if (stadiaDriveCmd && currentCommand == stadiaDriveCmd) currentCommand = "";
      if (stadiaLeaning && currentCommand == "puppet") currentCommand = "";
      stadiaDriveCmd = nullptr; stadiaLeaning = false;
      setFaceWithMode("sad", FACE_ANIM_ONCE);
    }
    return;
  }

  // 1. New report?
  if (stadiaSeq != lastSeq) {
    uint8_t buf[20]; size_t n;
    portENTER_CRITICAL(&stadiaMux);
    n = stadiaRawLen; memcpy(buf, stadiaRaw, n); lastSeq = stadiaSeq;
    portEXIT_CRITICAL(&stadiaMux);
    lastActivityMs = millis();              // using the controller counts as activity (no relax / sleep)
    if (stadiaPrintRaw) {
      Serial.print(F("[Stadia] raw"));
      for (size_t i = 0; i < n; i++) Serial.printf(" %02X", buf[i]);
      Serial.println();
    }
    if (stadiaOffset < 0) {                 // first report: is the report ID (0x03) in front?
      if (buf[0] == 0x03 && n >= 10 && buf[1] >= 8) stadiaOffset = 1;
      else if (buf[0] >= 8) stadiaOffset = 0;
      else return;                          // D-pad held while connecting: wait for a clean report
      Serial.printf("[Stadia] report layout detected (offset %d, %d bytes)\n", stadiaOffset, (int)n);
    }
    if ((int)n < stadiaOffset + 9) return;
    memcpy(r, buf + stadiaOffset, 9);
    if (!havePad) {                         // first report after connecting: no button edges yet
      havePad = true;
      memcpy(prev, r, 9);
      setFaceWithMode("happy", FACE_ANIM_ONCE);
      return;
    }

    // 2. Buttons: run the command on the press (not while held)
    for (int i = 0; i < PAD_BUTTON_COUNT; i++) {
      if (stadiaPressed(r, i) && !stadiaPressed(prev, i)) stadiaRun(padCmd[i], PAD_BUTTON_NAMES[i]);
    }
    memcpy(prev, r, 9);
  }
  if (!havePad) return;

  // 3. Left stick (or D-pad) = walk. Checked every 50 ms, because a stick held still
  //    sends no new reports, but the walk must keep going.
  unsigned long now = millis();
  if (now - lastDriveMs < 50) return;
  lastDriveMs = now;

  float x = (r[3] - 128) / 128.0f, y = (128 - r[4]) / 128.0f;     // y > 0 = stick pushed up
  switch (r[0]) {                                                  // D-pad counts as a full push
    case 0: y = 1; x = 0; break;  case 4: y = -1; x = 0; break;
    case 2: x = 1; y = 0; break;  case 6: x = -1; y = 0; break;
  }
  float mag = max(fabsf(x), fabsf(y));
  const char* want = nullptr;
  if (mag > STADIA_DEADZONE) {
    if (fabsf(y) >= fabsf(x)) want = y > 0 ? "cpg_trot" : "cpg_rev";
    else                      want = x > 0 ? "spin_right" : "spin_left";
  }
  if (want) {
    // speed: barely pushed = 50 %, all the way = 150 % (same scale as the Atech tilt driving)
    driveSpeedScale = constrain(0.5f + mag, 0.5f, 1.5f);
    driveSpeedSetMs = now;
    if (currentCommand != want) {
      Serial.printf("[Stadia] drive %s\n", want);
      startCommand(want, CONTROLLER_DRIVE_TIMEOUT_MS);
    } else {
      timedCommand = want; timedCommandDeadlineMs = now + CONTROLLER_DRIVE_TIMEOUT_MS;
    }
    stadiaDriveCmd = want;
    return;
  }
  if (stadiaDriveCmd) {                                            // stick let go: stop at once
    if (currentCommand == stadiaDriveCmd) currentCommand = "";
    stadiaDriveCmd = nullptr;
  }

  // 4. Right stick = lean the body (puppet mode), only while the robot is not doing something else
  float rx = (r[5] - 128) / 128.0f, ry = (128 - r[6]) / 128.0f;
  bool lean = max(fabsf(rx), fabsf(ry)) > STADIA_DEADZONE;
  if (lean && (currentCommand == "" || currentCommand == "puppet")) {
    puppetTargetPitch = ry * PUPPET_MAX_TILT_DEG;                  // stick up = nose down
    puppetTargetRoll  = rx * PUPPET_MAX_TILT_DEG;                  // stick right = right side down
    if (currentCommand != "puppet") startCommand("puppet", CONTROLLER_DRIVE_TIMEOUT_MS + 100);
    else { timedCommand = "puppet"; timedCommandDeadlineMs = now + CONTROLLER_DRIVE_TIMEOUT_MS + 100; }
    stadiaLeaning = true;
  } else if (stadiaLeaning && !lean) {
    puppetTargetPitch = 0; puppetTargetRoll = 0;                   // centre the stick: body levels, then stops
    stadiaLeaning = false;
  }
}

inline bool stadiaPadConnected() { return stadiaConnected; }

inline void printStadiaStatus() {
  Serial.printf("[Stadia] %s | device \"%s\" | saved pairings %d | layout offset %d | raw printing %s\n",
                stadiaConnected ? "CONNECTED" : "not connected (scanning)",
                stadiaName.c_str(), NimBLEDevice::getNumBonds(), stadiaOffset, stadiaPrintRaw ? "ON" : "off");
}
inline void stadiaToggleAdv() { stadiaPrintAdv = !stadiaPrintAdv; Serial.printf("[Stadia] printing every device heard: %s\n", stadiaPrintAdv ? "ON" : "off"); }
inline void stadiaToggleRaw() { stadiaPrintRaw = !stadiaPrintRaw; Serial.printf("[Stadia] raw printing %s\n", stadiaPrintRaw ? "ON" : "off"); }
inline void stadiaForget() {
  NimBLEDevice::deleteAllBonds();
  if (stadiaClient && stadiaClient->isConnected()) stadiaClient->disconnect();
  stadiaOffset = -1;
  Serial.println(F("[Stadia] Pairing deleted. Hold Stadia + Y to pair again."));
}

#else   // Stadia support off (or simulation)
inline void initStadiaPad() {}
void updateStadiaPad() {}
inline bool stadiaPadConnected() { return false; }
inline void printStadiaStatus() { Serial.println(F("[Stadia] Off: set STADIA_PAD_ENABLED 1 in config.h")); }
inline void stadiaToggleRaw() {}
inline void stadiaToggleAdv() {}
inline void stadiaForget() {}
#endif

#endif // SESAME_STADIA_BLE_H

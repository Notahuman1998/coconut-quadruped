// ============================================================================
// --- SESAME "COME HERE" REMOTE CONTROLLER (board: CONTROLLER_BOARD_NAME in config.h) ---
// ============================================================================
// Build / upload with:   pio run -e controller -t upload
//
// What it does:
//   1. Joins the robot's Wi-Fi access point as soon as it is powered, and keeps
//      re-joining if the link drops.
//   2. Sends the robot's signal strength (RSSI) to the robot ~10x per second.
//   3. Button press  -> robot starts walking toward this controller ("come").
//      Press again   -> robot stops.
//   4. OLED screen shows the signal strength (filtered, raw, noise, 5 s graph)
//      and a face whose emotion follows what the robot is doing.
//
// See include/homing.h for the robot side and the packet format.
// ============================================================================

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "config.h" // Wi-Fi name, HOMING_UDP_PORT, CONTROLLER_BUTTON_PINS, OLED pins (shared with the robot)
#include "screen/controller-display.h"

// Button pin(s) come from config.h -> CONTROLLER_BUTTON_PINS (button between pin and GND).
const uint8_t BUTTON_PINS[] = CONTROLLER_BUTTON_PINS;
const size_t BUTTON_COUNT = sizeof(BUTTON_PINS) / sizeof(BUTTON_PINS[0]);
const unsigned long DEBOUNCE_MS = 40;
const unsigned long SEND_INTERVAL_MS = 100;
const unsigned long WIFI_RETRY_MS = 5000;

enum RobotState { ROBOT_IDLE = 0, ROBOT_HOMING = 1, ROBOT_ARRIVED = 2, ROBOT_FAILED = 3, ROBOT_SCANNING = 4 };
int robotState = ROBOT_IDLE; // last state reported by the robot for our session

WiFiUDP udp;
bool udpStarted = false;
bool wasConnected = false;
unsigned long lastWifiAttemptMs = 0;

long session = 0;       // changes on every "come" press
bool calling = false;   // true while we are asking the robot to come
unsigned long lastSendMs = 0;
unsigned long lastPrintMs = 0;
unsigned long lastScreenMs = 0;

// ---- Signal filtering ----
// Wi-Fi RSSI jumps several dB from one reading to the next (reflections, body
// in the way, antenna angle). A median of the last 5 readings removes single
// spikes; that median is what we send to the robot. An extra moving average
// gives the steadier number shown big on the screen.
const int MEDIAN_N = 5;
int rawWindow[MEDIAN_N];
int rawCount = 0, rawHead = 0;
int lastRaw = -100;
int medianRssi = -100;
float displayRssi = -100.0f;

// Trend while the robot is coming: compare now vs ~3 s ago
const int TREND_N = 30; // 30 x 100 ms
float trendBuf[TREND_N];
int trendCount = 0, trendHead = 0;
float rssiTrend = 0.0f;

// Short-lived result face after the robot finishes
enum { RESULT_NONE, RESULT_ARRIVED, RESULT_FAILED } lastResult = RESULT_NONE;
unsigned long resultMs = 0;
const unsigned long RESULT_SHOW_MS = 5000;

bool btnStable[BUTTON_COUNT];
bool btnLastRead[BUTTON_COUNT];
unsigned long btnChangeMs[BUTTON_COUNT];

void resetSignalFilters() {
  rawCount = rawHead = 0;
  trendCount = trendHead = 0;
  rssiTrend = 0.0f;
  clearRssiHistory();
}

// Call once per 100 ms with a fresh WiFi.RSSI() reading
void updateSignal(int raw) {
  lastRaw = raw;
  rawWindow[rawHead] = raw;
  rawHead = (rawHead + 1) % MEDIAN_N;
  if (rawCount < MEDIAN_N) rawCount++;

  int sorted[MEDIAN_N];
  for (int i = 0; i < rawCount; i++) sorted[i] = rawWindow[i];
  for (int i = 1; i < rawCount; i++) { // insertion sort, 5 items
    int v = sorted[i], j = i - 1;
    while (j >= 0 && sorted[j] > v) { sorted[j + 1] = sorted[j]; j--; }
    sorted[j + 1] = v;
  }
  medianRssi = sorted[rawCount / 2];

  if (trendCount == 0) displayRssi = (float)medianRssi;
  else displayRssi += 0.2f * ((float)medianRssi - displayRssi);

  trendBuf[trendHead] = displayRssi;
  trendHead = (trendHead + 1) % TREND_N;
  if (trendCount < TREND_N) trendCount++;
  float oldest = trendBuf[(trendHead - trendCount + TREND_N) % TREND_N];
  rssiTrend = displayRssi - oldest;

  pushRssiHistory(raw);
}

void updateScreen(bool connected) {
  unsigned long now = millis();
  if (lastResult != RESULT_NONE && now - resultMs > RESULT_SHOW_MS) lastResult = RESULT_NONE;

  Emotion e;
  const char* status;
  if (!connected) {
    e = EMO_SLEEPY;        status = "Looking for robot...";
  } else if (lastResult == RESULT_ARRIVED) {
    e = EMO_LOVE;          status = "Arrived!";
  } else if (lastResult == RESULT_FAILED) {
    e = EMO_SAD;           status = "Robot stopped";
  } else if (calling && robotState == ROBOT_SCANNING) {
    e = EMO_FOCUSED;       status = "Robot looking around";
  } else if (calling) {
    if (rssiTrend >= 2.0f)       { e = EMO_EXCITED; status = "Coming - closer!"; }
    else if (rssiTrend <= -2.0f) { e = EMO_WORRIED; status = "Coming - farther"; }
    else                         { e = EMO_FOCUSED; status = "Coming..."; }
  } else {
    e = EMO_HAPPY;         status = "Ready - press button";
  }
  renderControllerScreen(connected, (int)lroundf(displayRssi), lastRaw, e, status);
}

void startWifi() {
  Serial.printf("[WiFi] Connecting to \"%s\"...\n", AP_SSID);
  WiFi.disconnect();
  WiFi.begin(AP_SSID, AP_PASS);
  lastWifiAttemptMs = millis();
}

void updateWifi() {
  bool connected = (WiFi.status() == WL_CONNECTED);
  if (connected && !wasConnected) {
    Serial.printf("[WiFi] Connected. Controller IP %s, robot at %s, RSSI %d dBm\n",
                  WiFi.localIP().toString().c_str(), WiFi.gatewayIP().toString().c_str(), WiFi.RSSI());
    if (!udpStarted) {
      udp.begin(HOMING_UDP_PORT);
      udpStarted = true;
    }
    resetSignalFilters();
  } else if (!connected && wasConnected) {
    Serial.println("[WiFi] Lost the robot. Reconnecting...");
    calling = false; // robot stops by itself when our packets stop
    startWifi();
  } else if (!connected && millis() - lastWifiAttemptMs > WIFI_RETRY_MS) {
    startWifi(); // robot not powered yet / out of range -> keep trying forever
  }
  wasConnected = connected;
}

// Returns true once per physical press (either pin)
bool buttonPressed() {
  bool pressed = false;
  for (size_t i = 0; i < BUTTON_COUNT; i++) {
    bool reading = (digitalRead(BUTTON_PINS[i]) == LOW);
    if (reading != btnLastRead[i]) {
      btnLastRead[i] = reading;
      btnChangeMs[i] = millis();
    }
    if (reading != btnStable[i] && millis() - btnChangeMs[i] > DEBOUNCE_MS) {
      btnStable[i] = reading;
      if (reading) {
        Serial.printf("[Button] Press detected on GPIO %d\n", BUTTON_PINS[i]);
        pressed = true;
      }
    }
  }
  return pressed;
}

void readRobotReplies() {
  while (udp.parsePacket() > 0) {
    char buf[48];
    int n = udp.read(buf, sizeof(buf) - 1);
    if (n <= 0) continue;
    buf[n] = '\0';

    long replySession = 0;
    int state = 0, rssi = 0;
    if (sscanf(buf, "STATE %ld %d %d", &replySession, &state, &rssi) != 3) continue;
    if (!calling || replySession != session) continue;
    robotState = state;

    if (state == ROBOT_ARRIVED) {
      Serial.println("[Robot] Arrived!");
      calling = false;
      lastResult = RESULT_ARRIVED;
      resultMs = millis();
    } else if (state == ROBOT_FAILED) {
      Serial.println("[Robot] Stopped before arriving (cancelled, timed out, or signal lost).");
      calling = false;
      lastResult = RESULT_FAILED;
      resultMs = millis();
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n--- Sesame Remote Controller (" CONTROLLER_BOARD_NAME ") ---");

  for (size_t i = 0; i < BUTTON_COUNT; i++) {
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
    btnStable[i] = btnLastRead[i] = (digitalRead(BUTTON_PINS[i]) == LOW);
    btnChangeMs[i] = 0;
  }

  for (size_t i = 0; i < BUTTON_COUNT; i++) {
    if (BUTTON_PINS[i] == CTRL_I2C_SDA || BUTTON_PINS[i] == CTRL_I2C_SCL) {
      Serial.printf("[Button] WARNING: button GPIO %d is also the screen's I2C pin! Move the button.\n",
                    BUTTON_PINS[i]);
    }
  }
  initControllerDisplay();
  renderControllerScreen(false, -100, -100, EMO_SLEEPY, "Starting...");

  session = (long)(esp_random() & 0x7FFF); // differs each boot so the robot sees a new session

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false); // keep the radio awake for steady RSSI readings
  startWifi();
}

void loop() {
  updateWifi();
  bool pressed = buttonPressed();
  bool connected = (WiFi.status() == WL_CONNECTED);

  if (pressed) {
    if (!connected) {
      Serial.println("[Button] Ignored: not connected to the robot yet.");
    } else if (!calling) {
      session++;
      calling = true;
      robotState = ROBOT_IDLE;
      lastResult = RESULT_NONE;
      Serial.println("[Button] Calling the robot: COME HERE");
    } else {
      calling = false;
      Serial.println("[Button] Telling the robot to STOP");
    }
  }

  if (connected && udpStarted) {
    readRobotReplies();

    if (millis() - lastSendMs >= SEND_INTERVAL_MS) {
      lastSendMs = millis();
      updateSignal((int)WiFi.RSSI());
      udp.beginPacket(WiFi.gatewayIP(), HOMING_UDP_PORT);
      udp.printf("SESAME %ld %d %d", session, calling ? 1 : 0, medianRssi);
      udp.endPacket();
    }

    if (millis() - lastPrintMs >= 1000) {
      lastPrintMs = millis();
      Serial.printf("RSSI raw %d | median %d | smooth %.1f | noise +-%d dB %s\n",
                    lastRaw, medianRssi, displayRssi, rssiNoise() / 2,
                    calling ? "(calling robot)" : "");
    }
  }

  if (millis() - lastScreenMs >= 100) { // ~10 fps
    lastScreenMs = millis();
    updateScreen(connected);
  }

  delay(5);
}

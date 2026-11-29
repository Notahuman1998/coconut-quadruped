// ======================================================================
// --- STANDALONE SIMULATION MAIN.CPP (FOR EXTERNAL WEB SIMULATOR) ---
// ======================================================================
// If your external simulator only accepts a single main.cpp + movement-sequences.h,
// copy and paste this file into the simulator's main.cpp editor!

#include <Arduino.h>
#include <ESP32Servo.h>

enum FaceAnimMode {
  FACE_ANIM_LOOP = 0,
  FACE_ANIM_ONCE = 1,
  FACE_ANIM_BOOMERANG = 2
};

// Global state for Animation
String currentCommand = "";

// ======================================================================
// --- CONFIGURATION ---
// ======================================================================
Servo servos[8];

// Sesame Distro Board Pinout
const int servoPins[8] = {15, 2, 23, 19, 4, 16, 17, 18};

// Subtrim values for each servo (offset in degrees)
int8_t servoSubtrim[8] = {0, 0, 0, 0, 0, 0, 0, 0};

// Animation constants
int frameDelay = 100;
int walkCycles = 10;
int motorCurrentDelay = 20; // ms delay between motor movements to prevent over-current

// Prototypes required by movement-sequences.h
void setServoAngle(uint8_t channel, int angle);
void setServoAngleSync(uint8_t channel, int angle);
void enterIdle();
void setFaceWithMode(const String& faceName, FaceAnimMode mode);
void delayWithFace(unsigned long ms);
bool pressingCheck(String cmd, int ms);
void recordInput();

#include "movement-sequences.h"

// ======================================================================
// --- SETUP ---
// ======================================================================
void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("-----------------------------------");
  Serial.println("   Sesame Robot Simulation   ");
  Serial.println("-----------------------------------");

  // PWM Init
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  for (int i = 0; i < 8; i++) {
    servos[i].setPeriodHertz(50);
    // Map 0-180 to approx 732-2929us
    servos[i].attach(servoPins[i], 732, 2929);
  }
  delay(10);
  runStandPose(1);
}

// ======================================================================
// --- LOOP ---
// ======================================================================
void loop() {
  if (currentCommand != "") {
    String cmd = currentCommand;
    if (cmd == "forward") runWalkPose();
    else if (cmd == "backward") runWalkBackward();
    else if (cmd == "left") runTurnLeft();
    else if (cmd == "right") runTurnRight();
    else if (cmd == "rest") { runRestPose(); if (currentCommand == "rest") currentCommand = ""; }
    else if (cmd == "stand") { runStandPose(1); if (currentCommand == "stand") currentCommand = ""; }
    else if (cmd == "wave") runWavePose();
    else if (cmd == "dance") runDancePose();
    else if (cmd == "swim") runSwimPose();
    else if (cmd == "point") runPointPose();
    else if (cmd == "pushup") runPushupPose();
    else if (cmd == "bow") runBowPose();
    else if (cmd == "cute") runCutePose();
    else if (cmd == "freaky") runFreakyPose();
    else if (cmd == "worm") runWormPose();
    else if (cmd == "shake") runShakePose();
    else if (cmd == "shrug") runShrugPose();
    else if (cmd == "dead") runDeadPose();
    else if (cmd == "crab") runCrabPose();
    else if (cmd == "trot") runTrotGait();
    else if (cmd == "bound") runBoundGait();
    else if (cmd == "pace") runPaceGait();
    else if (cmd == "crawl") runCrawlGait();
    else if (cmd == "strafe_left") runStrafeLeft();
    else if (cmd == "strafe_right") runStrafeRight();
    else if (cmd == "balance") { runBalancePose(); if (currentCommand == "balance") currentCommand = ""; }
    else if (cmd == "moonwalk") runMoonwalk();
    else if (cmd == "prowl") runProwlGait();
    else if (cmd == "wiggle") { runWigglePose(); if (currentCommand == "wiggle") currentCommand = ""; }
    else if (cmd == "twist") { runTwistPose(); if (currentCommand == "twist") currentCommand = ""; }
    else if (cmd == "bounce") { runBouncePose(); if (currentCommand == "bounce") currentCommand = ""; }
    else if (cmd == "cpg_trot") runCpgTrotGait();
    else if (cmd == "lion") runLionSprintGait();
    else if (cmd == "spin_left") runSpinLeft();
    else if (cmd == "spin_right") runSpinRight();
    else if (cmd == "vortex") runVortexSpin();
  }

  // Serial CLI for debugging and triggering all poses/gaits in the simulator
  if (Serial.available()) {
    static char command_buffer[32];
    static byte buffer_pos = 0;
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (buffer_pos > 0) {
        command_buffer[buffer_pos] = '\0';
        int motorNum, angle;
        recordInput();
        if (strcmp(command_buffer, "run walk") == 0 || strcmp(command_buffer, "rn wf") == 0) { currentCommand = "forward"; runWalkPose(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn wb") == 0) { currentCommand = "backward"; runWalkBackward(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn tl") == 0) { currentCommand = "left"; runTurnLeft(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn tr") == 0) { currentCommand = "right"; runTurnRight(); currentCommand = ""; }
        else if (strcmp(command_buffer, "run rest") == 0 || strcmp(command_buffer, "rn rs") == 0) runRestPose();
        else if (strcmp(command_buffer, "run stand") == 0 || strcmp(command_buffer, "rn st") == 0) runStandPose(1);
        else if (strcmp(command_buffer, "rn wv") == 0) { currentCommand = "wave"; runWavePose(); }
        else if (strcmp(command_buffer, "rn dn") == 0) { currentCommand = "dance"; runDancePose(); }
        else if (strcmp(command_buffer, "rn sw") == 0) { currentCommand = "swim"; runSwimPose(); }
        else if (strcmp(command_buffer, "rn pt") == 0) { currentCommand = "point"; runPointPose(); }
        else if (strcmp(command_buffer, "rn pu") == 0) { currentCommand = "pushup"; runPushupPose(); }
        else if (strcmp(command_buffer, "rn bw") == 0) { currentCommand = "bow"; runBowPose(); }
        else if (strcmp(command_buffer, "rn ct") == 0) { currentCommand = "cute"; runCutePose(); }
        else if (strcmp(command_buffer, "rn fk") == 0) { currentCommand = "freaky"; runFreakyPose(); }
        else if (strcmp(command_buffer, "rn wm") == 0) { currentCommand = "worm"; runWormPose(); }
        else if (strcmp(command_buffer, "rn sk") == 0) { currentCommand = "shake"; runShakePose(); }
        else if (strcmp(command_buffer, "rn sg") == 0) { currentCommand = "shrug"; runShrugPose(); }
        else if (strcmp(command_buffer, "rn dd") == 0) { currentCommand = "dead"; runDeadPose(); }
        else if (strcmp(command_buffer, "rn cb") == 0) { currentCommand = "crab"; runCrabPose(); }
        else if (strcmp(command_buffer, "rn trt") == 0) { currentCommand = "trot"; runTrotGait(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn bd") == 0) { currentCommand = "bound"; runBoundGait(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn pc") == 0) { currentCommand = "pace"; runPaceGait(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn cr") == 0) { currentCommand = "crawl"; runCrawlGait(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn sl") == 0) { currentCommand = "strafe_left"; runStrafeLeft(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn sr") == 0) { currentCommand = "strafe_right"; runStrafeRight(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn bl") == 0) { currentCommand = "balance"; runBalancePose(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn mw") == 0) { currentCommand = "moonwalk"; runMoonwalk(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn pr") == 0) { currentCommand = "prowl"; runProwlGait(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn wg") == 0) { currentCommand = "wiggle"; runWigglePose(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn tw") == 0) { currentCommand = "twist"; runTwistPose(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn bc") == 0) { currentCommand = "bounce"; runBouncePose(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn cpg") == 0) { currentCommand = "cpg_trot"; runCpgTrotGait(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn ln") == 0) { currentCommand = "lion"; runLionSprintGait(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn spl") == 0) { currentCommand = "spin_left"; runSpinLeft(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn spr") == 0) { currentCommand = "spin_right"; runSpinRight(); currentCommand = ""; }
        else if (strcmp(command_buffer, "rn vx") == 0) { currentCommand = "vortex"; runVortexSpin(); currentCommand = ""; }
        else if (strcmp(command_buffer, "subtrim") == 0 || strcmp(command_buffer, "st") == 0) {
          Serial.println("Subtrim values:");
          for (int i = 0; i < 8; i++) {
            Serial.print("Motor "); Serial.print(i); Serial.print(": ");
            if (servoSubtrim[i] >= 0) Serial.print("+");
            Serial.println(servoSubtrim[i]);
          }
        }
        else if (strncmp(command_buffer, "all ", 4) == 0) {
          if (sscanf(command_buffer + 4, "%d", &angle) == 1) {
            for (int i = 0; i < 8; i++) setServoAngle(i, angle);
            Serial.print("All servos set to "); Serial.println(angle);
          }
        }
        else if (sscanf(command_buffer, "%d %d", &motorNum, &angle) == 2) {
          if (motorNum >= 0 && motorNum < 8) {
            setServoAngle(motorNum, angle);
            Serial.print("Servo "); Serial.print(motorNum); Serial.print(" set to "); Serial.println(angle);
          } else {
            Serial.println("Invalid motor number (0-7)");
          }
        }
        buffer_pos = 0;
      }
    } else if (buffer_pos < sizeof(command_buffer) - 1) {
      command_buffer[buffer_pos++] = c;
    }
  }
}

// ======================================================================
// --- SIMULATION HELPER IMPLEMENTATIONS ---
// ======================================================================
void setServoAngle(uint8_t channel, int angle) {
  if (channel < 8) {
    int adjustedAngle = constrain(angle + servoSubtrim[channel], 0, 180);
    servos[channel].write(adjustedAngle);
    delayWithFace(motorCurrentDelay);
  }
}

void setServoAngleSync(uint8_t channel, int angle) {
  if (channel < 8) {
    int adjustedAngle = constrain(angle + servoSubtrim[channel], 0, 180);
    servos[channel].write(adjustedAngle);
  }
}

void enterIdle() {}
void setFaceWithMode(const String& faceName, FaceAnimMode mode) { (void)faceName; (void)mode; }
void delayWithFace(unsigned long ms) { delay(ms); }
void recordInput() {}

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


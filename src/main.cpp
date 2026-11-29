#include <Arduino.h>

// Uncomment the line below (or pass -DSESAME_SIMULATION in platformio.ini)
// to compile in pure Simulation Mode (disables Wi-Fi & OLED hardware dependencies)
// #define SESAME_SIMULATION

#include "config.h"
#include "servo-controller.h"
#include "screen/face-display.h"
#include "network-manager.h"
#include "movement-sequences.h"
#include "command-processor.h"
#include <esp_sleep.h>

// ======================================================================
// --- POWER MANAGEMENT (IDLE SERVO RELAX & 15-MIN DEEP SLEEP) ---
// ======================================================================
inline void checkPowerSavingAndDeepSleep() {
  // If a continuous movement command is actively running, keep timer fresh
  if (currentCommand != "") {
    lastActivityMs = millis();
    return;
  }

  unsigned long idleDurationMs = millis() - lastActivityMs;

  // Stage 1: After 30 seconds of idle, cut PWM holding current to all 8 servos
  if (!servosRelaxed && idleDurationMs >= SERVO_IDLE_RELAX_MS) {
    relaxServos();
  }

  // Stage 2: After 15 minutes of total inactivity, enter full hardware Deep Sleep
  if (idleDurationMs >= DEEP_SLEEP_TIMEOUT_MS) {
    Serial.println("===================================================");
    Serial.println("[Power] 15 minutes of inactivity -> Entering Deep Sleep!");
    Serial.println("        Press RST button (or power cycle) to wake up.");
    Serial.println("===================================================");

    // 1. Gently lower robot into Rest Pose so it doesn't collapse when powered down
    runRestPose();
    delay(200);

    // 2. Cut all 8 Servo PWM channels AND put PCA9685 oscillator to sleep
    sleepServoDriver();

    // 3. Turn off OLED display panel & internal charge pump
    sleepDisplay();

#ifndef SESAME_SIMULATION
    // 4. Shut down Wi-Fi radio cleanly
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
#endif

    Serial.flush();
    delay(50);

    // 5. Enter ESP32 Deep Sleep (CPU, RAM, Wi-Fi, I2C all powered OFF -> ~15uA)
    esp_deep_sleep_start();
  }
}

// ======================================================================
// --- POWER-ON STAND-UP, SLOWLY ---
// ======================================================================
// At power-on the code does NOT know where the legs are: hobby servos cannot report their
// position. Before, the code assumed "already standing", so the first stand switched all
// 8 servos on at once and they jumped to the stand angles at full speed: a current spike
// and a hard jerk on the gears, every single boot. Now:
//   1. Assume the safest pose: lying on the belly, legs out (all 90 deg).
//   2. Switch the servos on one by one at 90 deg, feet first (wakeServosGently()).
//      Each moves alone, mostly without the robot's weight on it.
//   3. Glide slowly from there to standing (STARTUP_STAND_MS in config.h).
void startupStandUp() {
  Serial.println(F("[Boot] Standing up slowly..."));
  setFaceWithMode("sleepy", FACE_ANIM_BOOMERANG);
  for (int i = 0; i < 8; i++) currentServoAngles[i] = 90;    // 1. assume lying down
#ifdef USE_PCA9685
  wakeServosGently();                                        // 2. one by one, feet first
#else
  for (int i = 0; i < 8; i++) { setServoAngleSync(i, 90); delay(60); }
#endif
  delayWithFace(500);                                        // let them arrive
  smoothMoveServosTo(STAND_POSE, STARTUP_STAND_MS);          // 3. slow glide up (both: config.h)
  setFaceWithMode("happy", FACE_ANIM_ONCE);
}

// ======================================================================
// --- SETUP ---
// ======================================================================
void setup() {
#ifndef SESAME_SIMULATION
  // Run ESP32 at 80MHz instead of 160MHz to cut CPU heat & 3.3V LDO thermal load by ~45%
  // (80MHz is still >100x faster than needed for 50Hz CPG/PID & OLED updates!)
  setCpuFrequencyMhz(80);
#endif
  Serial.begin(115200);
  randomSeed(micros());

  Serial.println("-----------------------------------");
#ifdef SESAME_SIMULATION
  Serial.println("   " ROBOT_NAME " Robot Simulation   ");
#else
  Serial.println("   " ROBOT_NAME " Robot on " ROBOT_BOARD_NAME);
#endif
  Serial.println("-----------------------------------");

  // 1. Initialize 8-DOF Servo PWM Controller
  initServos();

  // 1.5 Recover & Persist 50Hz Stress-Test Step Count & Saved Behavior Macro
  initStressTestRecorder();
  Serial.printf("[Boot] Why did I (re)start? %s\n", stressResetReason.c_str());   // "Brownout" = the power dipped
  initRecorder();

  // 2. Initialize SSD1306 OLED Face Display
  initDisplay();

  // 3. Initialize Wi-Fi AP/STA, Captive Portal & HTTP Server
  initMoveStudio();         // custom moves + controller map from flash (before the controller starts)
  initNetwork();
  initStadiaPad();          // Stadia controller over Bluetooth (config.h section 9b)

  // 4. Enter Initial Standing Pose & Initialize MPU6050 6-Axis IMU
  startupStandUp();        // slowly, servos switched on one by one (see above)
  initImu();               // after standing: the IMU takes "level" from the pose it is in now

  // 5. Start the INMP441 microphone (background task) for sound commands
  initMic();
  initWordRecognizer();   // teach-by-example words on the robot mic (needs the mic running)
  enterIdle();
  Serial.println("Ready. Serial: 'rn wf' walk, 'rn pty' party, 'rn cm' come here, 'say walk' text command, 'words'/'teach 0' taught words, 'alive on', 'rn bt' beat dance, 'mic', 'i2c', 'pca'.");
}

// ======================================================================
// --- MAIN LOOP ---
// ======================================================================
void loop() {
  // 1. Handle HTTP, Captive Portal DNS, and Non-Blocking Wi-Fi Provisioning
  updateNetwork();

  // 2. Update OLED Face Frame Animations & Wi-Fi Banner Scroll
  updateIdleBlink();
  updateAnimatedFace();
  updateWifiInfoScroll();

  // 3. Poll MPU6050 IMU for Automatic Pet Reflexes (Tip-Over, Pick-Up, Shake)
  updateImuReactions();
  updateFallRecovery();   // on its side / back for 1.5 s -> starts the self-righting solver

  // 4. Stadia controller, then run whatever currentCommand says (see CODE_MAP.md section 1)
  updateStadiaPad();       // Stadia controller buttons / sticks
  executeActiveCommand();

  // 5. Serial monitor commands
  handleSerialCli();

  // 6. Voice & sound: taught words first (speech), then clap/burst counting
  updateWordRecognizer();
  updateSoundCommands();

  // 7. "Alive" pet mode reactions (only when enabled and no command is running)
  updateAliveMode();
  checkTimedCommand();

  // 8. Relax the servos after 30 s idle, deep sleep after 15 min
  checkPowerSavingAndDeepSleep();

  // 9. Give the CPU a short rest (keeps the regulator cool)
  delay(5);
}

#ifndef SESAME_COMMAND_PROCESSOR_H
#define SESAME_COMMAND_PROCESSOR_H

#include <Arduino.h>
#include "config.h"
#include "screen/face-display.h"
#include "servo-controller.h"
#include "movement-sequences.h"
#include "imu-sensor.h"
#include "homing.h"
#include "sensors/mic-inmp441.h"
#include "voice/voice-control.h"
#include "voice/word-recognizer.h"
#include "sensors/sound-commands.h"
#include "behaviors/beat-dance.h"
#include "behaviors/rhythm-echo.h"
#include "behaviors/alive-mode.h"
#include "behaviors/puppet-mode.h"
#include "behaviors/fall-recovery.h"
#include "gamepad/stadia-ble.h"


// ======================================================================
// --- COMMAND DISPATCHER & SERIAL CLI ---
// ======================================================================

inline void executeActiveCommand() {
  if (currentCommand == "") return;

  String cmd = currentCommand;
  // Standard directional gaits
  if (cmd == "forward") runWalkPose();
  else if (cmd == "backward") runWalkBackward();
  else if (cmd == "left") runTurnLeft();
  else if (cmd == "right") runTurnRight();
  // Core poses
  else if (cmd == "rest") { runRestPose(); if (currentCommand == "rest") currentCommand = ""; }
  else if (cmd == "pack") { runPackPose(); if (currentCommand == "pack") currentCommand = ""; }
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
  // Quadruped keyframe gaits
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
  // 50Hz Sinusoidal CPG gaits
  else if (cmd == "cpg_trot") runCpgTrotGait();
  else if (cmd == "cpg_rev") runCpgReverseGait();
  else if (cmd == "stress_test") runSmoothStressTestGait();
  else if (cmd == "lion") runLionSprintGait();
  else if (cmd == "spin_left") runSpinLeft();
  else if (cmd == "spin_right") runSpinRight();
  else if (cmd == "vortex") runVortexSpin();
  else if (cmd == "figure8") runFigure8Gait();
  else if (cmd == "boxing") runShadowBoxerGait();
  else if (cmd == "stomp") runDinoStompGait();
  else if (cmd == "drunk") runDrunkGait();
  else if (cmd == "jump") { runJumpPose(); if (currentCommand == "jump") currentCommand = ""; }
  // Emotion moves (movements/emotions.h): they clear currentCommand themselves
  else if (cmd == "happy") runHappyPose();
  else if (cmd == "sad") runSadPose();
  else if (cmd == "angry") runAngryPose();
  else if (cmd == "scared") runScaredPose();
  else if (cmd == "love") runLovePose();
  else if (cmd == "curious") runCuriousPose();
  else if (cmd == "sleepy") runSleepyPose();
  else if (cmd == "surprised") runSurprisedPose();
  else if (cmd == "shy") runShyPose();
  else if (cmd == "imu_balance") runImuBalanceMode();
  else if (cmd == "imu_3leg") runImuThreeLegBalanceMode();
  else if (cmd == "imu_2leg") runImuTwoLegBalanceMode(false);
  else if (cmd == "imu_2leg_diy") runImuTwoLegBalanceMode(true);
  else if (cmd == "imu_walk") runImuStraightWalkMode(false);
  else if (cmd == "imu_walk_diy") runImuStraightWalkMode(true);
  else if (cmd == "imu_climb") runImuClimbMode();
  else if (cmd == "imu_rl") runImuRlTrainerMode();
  else if (cmd == "imu_recover") { executeSmartSelfRighting(); if (currentCommand == "imu_recover") currentCommand = ""; }
  else if (cmd == "sr_1") { runSelfRightPrimitive(1); if (currentCommand == "sr_1") currentCommand = ""; }
  else if (cmd == "sr_2") { runSelfRightPrimitive(2); if (currentCommand == "sr_2") currentCommand = ""; }
  else if (cmd == "sr_3") { runSelfRightPrimitive(3); if (currentCommand == "sr_3") currentCommand = ""; }
  else if (cmd == "sr_4") { runSelfRightPrimitive(4); if (currentCommand == "sr_4") currentCommand = ""; }
  else if (cmd == "rec_play") { runRecordedSequence(); }
  else if (cmd == "come") runComeHomeMode();
  // Fun & creative gaits ("New Grooves")
  else if (cmd == "party") runPartyGait();
  else if (cmd == "army_crawl") runArmyCrawlGait();
  else if (cmd == "ripple") runRippleGait();
  else if (cmd == "tiptoe") runTiptoeGait();
  else if (cmd == "limp") runLimpGait();
  else if (cmd == "zombie") runZombieGait();
  else if (cmd == "salsa") runSalsaGait();
  else if (cmd == "sprinkler") runSprinklerDance();
  // Crazy modes (include/behaviors/)
  else if (cmd == "wave_left") runWaveSide(true);
  else if (cmd == "wave_right") runWaveSide(false);
  else if (cmd == "puppet") runPuppetMode();
  else if (cmd == "beat") runBeatDance();
  else if (cmd == "echo") runRhythmEcho();
  // Beginner Studio (studio/move-studio.h): custom moves my1..my8 and the live slider pose
  else if (cmd.length() == 3 && cmd.startsWith("my")) runCustomMove(cmd[2] - '1');
  else if (cmd == "studio_pose") runStudioPose();
}

// Plays back the recorded macro sequence (Command steps with exact duration + Keyframe poses)
inline void runRecordedSequence() {
  if (recCount <= 0) {
    currentCommand = "";
    return;
  }
  if (recRecording) recorderStop();

  recPlaying = true;
  recAbortRequested = false;
  Serial.printf("[Recorder] Playing %d recorded step(s)...\n", recCount);

  do {
    for (int i = 0; i < recCount && !recAbortRequested; i++) {
      recPlayIdx = i;
      const RecStep &s = recSteps[i];
      if (s.type == REC_STEP_KEYFRAME) {
        int target[8];
        for (int k = 0; k < 8; k++) target[k] = s.ang[k];
        smoothMoveServosTo(target, s.transMs);
        unsigned long holdStart = millis();
        while (!recAbortRequested && (millis() - holdStart) < s.durMs) {
          updateNetwork();
          delay(5);
        }
      } else {
        uint32_t d = (s.durMs > 0) ? s.durMs : 1200UL;
        if (s.cmd[0] == '\0') {
          runStandPose(1);
          unsigned long waitStart = millis();
          while (!recAbortRequested && (millis() - waitStart) < d) {
            updateNetwork();
            delay(5);
          }
        } else {
          currentCommand = String(s.cmd);
          recStepDeadlineMs = millis() + d;
          while (!recAbortRequested && (long)(millis() - recStepDeadlineMs) < 0 && currentCommand == String(s.cmd)) {
            executeActiveCommand();
            updateNetwork();
            delay(4);
          }
          recStepDeadlineMs = 0;
        }
      }
    }
  } while (recLoop && !recAbortRequested && recCount > 0);

  recStepDeadlineMs = 0;
  recPlaying = false;
  recPlayIdx = -1;
  if (!recAbortRequested) {
    currentCommand = "";
    runStandPose(1);
  }
  Serial.println(F("[Recorder] Playback finished."));
}

inline void handleSerialCli() {
  if (!Serial.available()) return;

  static char command_buffer[64];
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
      else if (strcmp(command_buffer, "rn jp") == 0 || strcmp(command_buffer, "jump") == 0) { currentCommand = "jump"; runJumpPose(); currentCommand = ""; }
      else if (strcmp(command_buffer, "rn cm") == 0) { currentCommand = "come"; }
      else if (strcmp(command_buffer, "rn pty") == 0) { currentCommand = "party"; }
      else if (strcmp(command_buffer, "rn ac") == 0) { currentCommand = "army_crawl"; }
      else if (strcmp(command_buffer, "rn rp") == 0) { currentCommand = "ripple"; }
      else if (strcmp(command_buffer, "rn tt") == 0) { currentCommand = "tiptoe"; }
      else if (strcmp(command_buffer, "rn lp") == 0) { currentCommand = "limp"; }
      else if (strcmp(command_buffer, "rn zb") == 0) { currentCommand = "zombie"; }
      else if (strcmp(command_buffer, "rn ss") == 0) { currentCommand = "salsa"; }
      else if (strcmp(command_buffer, "rn spk") == 0) { currentCommand = "sprinkler"; }
      else if (strcmp(command_buffer, "stop") == 0) { currentCommand = ""; Serial.println("Stopped."); }
      else if (strcmp(command_buffer, "rn wl") == 0) { currentCommand = "wave_left"; }
      else if (strcmp(command_buffer, "rn wr") == 0) { currentCommand = "wave_right"; }
      else if (strcmp(command_buffer, "rn bt") == 0) { currentCommand = "beat"; }
      else if (strcmp(command_buffer, "rn ec") == 0) { currentCommand = "echo"; }
      else if (strcmp(command_buffer, "alive on") == 0) { aliveModeEnabled = true; Serial.println("[Alive] ON"); }
      else if (strcmp(command_buffer, "alive off") == 0) { aliveModeEnabled = false; Serial.println("[Alive] OFF"); }
      else if (strcmp(command_buffer, "fall") == 0) {
        readImuCalibrated();
        Serial.printf("[Fall] %s | IMU %s | tilt %.0f deg (fallen above %.0f) | roll %.0f pitch %.0f | tries %d/%d%s\n",
                      fallRecoveryEnabled ? "ON" : "OFF", imuConnected ? "connected" : "NOT FOUND", imuTiltDeg, FALL_TILT_DEG,
                      imuRoll, imuPitch, (int)fallAttempts, (int)FALL_MAX_ATTEMPTS, fallGaveUp ? " | GAVE UP (stand me up)" : "");
      }
      else if (strcmp(command_buffer, "fall on") == 0) { fallRecoveryEnabled = true; fallAttempts = 0; fallGaveUp = false; Serial.println("[Fall] Auto self-righting ON"); }
      else if (strcmp(command_buffer, "fall off") == 0) { fallRecoveryEnabled = false; Serial.println("[Fall] Auto self-righting OFF"); }
      else if (strncmp(command_buffer, "say ", 4) == 0) { handleSpokenText(String(command_buffer + 4), "serial"); }
      else if (strncmp(command_buffer, "teach ", 6) == 0) { wordTeach(atoi(command_buffer + 6)); }
      else if (strncmp(command_buffer, "forget ", 7) == 0) { wordClear(atoi(command_buffer + 7)); Serial.println("[Words] Slot cleared."); }
      else if (strcmp(command_buffer, "words") == 0) {
        Serial.printf("[Words] recognizer %s, %s, match limit %.0f\n", wordRecognizerReady ? "ready" : "NOT ready",
                      wordRecognizerEnabled ? "enabled" : "disabled", wordAcceptDistance());
        for (int i = 0; i < WR_SLOTS; i++)
          Serial.printf("  slot %d: \"%s\" -> %s  (%d/%d examples)\n", i, wordSlots[i].name, wordSlots[i].cmd, wordTemplateCount(i), WR_TEMPLATES);
      }
      else if (strcmp(command_buffer, "mic") == 0) { printMicStatus(); }
      else if (strcmp(command_buffer, "standup") == 0) { startupStandUp(); }
      else if (strcmp(command_buffer, "pad") == 0) { printStadiaStatus(); }
      else if (strcmp(command_buffer, "pad raw") == 0) { stadiaToggleRaw(); }
      else if (strcmp(command_buffer, "pad debug") == 0) { stadiaToggleAdv(); }
      else if (strcmp(command_buffer, "pad forget") == 0) { stadiaForget(); }
      else if (strcmp(command_buffer, "mic on") == 0) { soundCommandsEnabled = true; Serial.println("[Sound] Sound commands ON"); }
      else if (strcmp(command_buffer, "mic off") == 0) { soundCommandsEnabled = false; Serial.println("[Sound] Sound commands OFF"); }
      else if (strncmp(command_buffer, "mic gate ", 9) == 0) {
        // absolute loudness a burst must reach (dBFS, e.g. -16 strict, -25 quiet room)
        micBurstMinLevelDb = constrain(atof(command_buffer + 9), -60.0, 0.0);
        Serial.printf("[Sound] gate = %.1f dB (a burst must be louder than this). Not saved: put it in MIC_BURST_MIN_LEVEL_DB.\n", (float)micBurstMinLevelDb);
      }
      else if (strncmp(command_buffer, "mic jump ", 9) == 0) {
        // how far above the room noise a burst must jump (dB)
        micBurstDb = constrain(atof(command_buffer + 9), 4.0, 40.0);
        Serial.printf("[Sound] jump = %.1f dB above room noise. Not saved: put it in MIC_BURST_DB.\n", (float)micBurstDb);
      }
      else if (strcmp(command_buffer, "mic test") == 0) {
        // 10 s of listening. Stay quiet the whole time: this measures the NOISE, not your voice.
        if (!micRunning) { Serial.println("[Mic] Not running."); }
        else {
          Serial.printf("[Mic] Measuring noise for 10 s, stay quiet... (servos %s)\n", servosRelaxed ? "RELAXED" : "POWERED / holding");
          float mn = 0, mx = -120, sum = 0; int n = 0, over = 0;
          int burstsBefore = micBurstCount;
          unsigned long t0 = millis();
          while (millis() - t0 < 10000UL) {
            float d = micLevelDb;
            if (n == 0 || d < mn) mn = d;
            if (d > mx) mx = d;
            sum += d; n++;
            if (d > micBurstMinLevelDb) over++;
            delay(25);
          }
          Serial.printf("[Mic] noise: quietest %.1f | average %.1f | loudest %.1f dB | room floor %.1f dB\n", mn, sum / n, mx, (float)micFloorDb);
          Serial.printf("[Mic] now: gate %.1f dB, jump %.1f dB | noise went over the gate %d%% of the time | false bursts %d\n",
                        (float)micBurstMinLevelDb, (float)micBurstDb, over * 100 / max(1, n), micBurstCount - burstsBefore);
          float suggest = constrain(mx + 8.0f, -45.0f, -10.0f);
          Serial.printf("[Mic] suggestion: \"mic gate %.0f\" (loudest noise + 8 dB). Then clap / say BACK-PACK and check it counts.\n", suggest);
          if (mx - mn > 15.0f) Serial.println("[Mic] noise jumps a lot (> 15 dB). Run \"mic test\" again with servos relaxed vs holding: if it is much quieter relaxed, the noise is electrical from the servos.");
        }
      }
      else if (strcmp(command_buffer, "rn ib") == 0) { currentCommand = "imu_balance"; }
      else if (strcmp(command_buffer, "rn 3l") == 0) { currentCommand = "imu_3leg"; }
      else if (strcmp(command_buffer, "rn 2l") == 0) { currentCommand = "imu_2leg"; }
      else if (strcmp(command_buffer, "rn 2ld") == 0) { currentCommand = "imu_2leg_diy"; }
      else if (strcmp(command_buffer, "rn iw") == 0) { currentCommand = "imu_walk"; }
      else if (strcmp(command_buffer, "rn iwd") == 0) { currentCommand = "imu_walk_diy"; }
      else if (strcmp(command_buffer, "rn clb") == 0) { currentCommand = "imu_climb"; }
      else if (strcmp(command_buffer, "rn rl") == 0) { currentCommand = "imu_rl"; }
      else if (strcmp(command_buffer, "rn rec") == 0) { executeSmartSelfRighting(); }
      else if (strcmp(command_buffer, "imu") == 0) {
        if (!imuConnected) {
          Serial.println("[IMU] MPU6050 not detected on I2C bus (0x68/0x69).");
        } else {
#ifndef SESAME_SIMULATION
          readImuCalibrated();
#endif
          Serial.printf("[IMU] Pitch: %.1f deg | Roll: %.1f deg | G-Force: %.2fg | Temp: %.1f C\n",
                        imuPitch, imuRoll, imuGForce, imuTempC);
        }
      }
      else if (strcmp(command_buffer, "i2c") == 0) {
#ifndef SESAME_SIMULATION
        // List every device on the shared I2C bus (PCA9685 = 0x40, OLED = 0x3C, MPU6050 = 0x68)
        Serial.printf("[I2C] Scanning SDA=GPIO%d SCL=GPIO%d...\n", I2C_SDA, I2C_SCL);
        int found = 0;
        for (uint8_t addr = 1; addr < 127; addr++) {
          Wire.beginTransmission(addr);
          if (Wire.endTransmission() == 0) {
            Serial.printf("  -> 0x%02X %s\n", addr,
                          (addr == 0x40) ? "(PCA9685 servo driver)" :
                          (addr == 0x70) ? "(PCA9685 all-call address)" :
                          (addr == 0x3C || addr == 0x3D) ? "(SSD1306 OLED)" :
                          (addr == 0x68 || addr == 0x69) ? "(MPU6050 IMU)" : "");
            found++;
          }
        }
        Serial.printf("[I2C] %d device(s) found.\n", found);
#endif
      }
#ifdef USE_PCA9685
      else if (strcmp(command_buffer, "pca") == 0) {
        // Read back PCA9685 registers to prove the chip is alive and configured for 50Hz
        auto readReg = [](uint8_t reg, uint8_t &val) -> bool {
          Wire.beginTransmission(PCA9685_I2C_ADDR);
          Wire.write(reg);
          if (Wire.endTransmission() != 0) return false;
          if (Wire.requestFrom((uint8_t)PCA9685_I2C_ADDR, (uint8_t)1) != 1) return false;
          val = Wire.read();
          return true;
        };
        uint8_t mode1 = 0, mode2 = 0, prescale = 0;
        if (!readReg(0x00, mode1) || !readReg(0x01, mode2) || !readReg(0xFE, prescale)) {
          Serial.println("[PCA] No answer from PCA9685 at 0x40 -> check SDA/SCL/VCC/GND wiring.");
        } else {
          int expected = (int)lroundf(PCA9685_OSC_FREQ / (4096.0f * SERVO_PWM_FREQ_HZ)) - 1;
          Serial.printf("[PCA] MODE1=0x%02X (sleep bit %s) MODE2=0x%02X PRESCALE=%d (expected %d for %dHz)\n",
                        mode1, (mode1 & 0x10) ? "ON -> oscillator stopped!" : "off = running",
                        mode2, prescale, expected, SERVO_PWM_FREQ_HZ);
          Serial.printf("[PCA] servosRelaxed=%s\n", servosRelaxed ? "YES (outputs off until next move)" : "no");
          for (uint8_t ch = 0; ch < 8; ch++) {
            uint8_t onL, onH, offL, offH;
            uint8_t base = 0x06 + 4 * ch;
            if (readReg(base, onL) && readReg(base + 1, onH) && readReg(base + 2, offL) && readReg(base + 3, offH)) {
              int on = ((onH & 0x0F) << 8) | onL, off = ((offH & 0x0F) << 8) | offL;
              bool fullOff = offH & 0x10;
              int widthTicks = (off - on + 4096) % 4096;
              Serial.printf("  CH%d angle=%3d  pulse=%s\n", ch, currentServoAngles[ch],
                            fullOff ? "OFF" : String((int)(widthTicks * 20000L / 4096)).c_str());
            }
          }
        }
      }
#endif
      else if (strcmp(command_buffer, "imu cal") == 0) {
#ifndef SESAME_SIMULATION
        calibrateImuLevel();
#endif
      }
      else if (strncmp(command_buffer, "face ", 5) == 0 || strncmp(command_buffer, "fc ", 3) == 0) {
        const char* faceName = (command_buffer[1] == 'c') ? command_buffer + 3 : command_buffer + 5;
        if (strlen(faceName) > 0) {
          currentCommand = "";
          setFace(String(faceName));
          Serial.print("Face set to ");
          Serial.println(faceName);
        } else {
          Serial.println("Usage: face <name>");
        }
      }
      else if (strcmp(command_buffer, "subtrim") == 0 || strcmp(command_buffer, "st") == 0) {
        Serial.println("Subtrim values:");
        for (int i = 0; i < 8; i++) {
          Serial.print("Motor "); Serial.print(i); Serial.print(": ");
          if (servoSubtrim[i] >= 0) Serial.print("+");
          Serial.println(servoSubtrim[i]);
        }
      }
      else if (strcmp(command_buffer, "subtrim save") == 0 || strcmp(command_buffer, "st save") == 0) {
        Serial.println("Copy and paste this into your code:");
        Serial.print("int8_t servoSubtrim[8] = {");
        for (int i = 0; i < 8; i++) {
          Serial.print(servoSubtrim[i]);
          if (i < 7) Serial.print(", ");
        }
        Serial.println("};");
      }
      else if (strncmp(command_buffer, "subtrim reset", 13) == 0 || strncmp(command_buffer, "st reset", 8) == 0) {
        for (int i = 0; i < 8; i++) servoSubtrim[i] = 0;
        Serial.println("All subtrim values reset to 0");
      }
      else if (strncmp(command_buffer, "subtrim ", 8) == 0 || strncmp(command_buffer, "st ", 3) == 0) {
        const char* params = (command_buffer[1] == 't') ? command_buffer + 3 : command_buffer + 8;
        int trimMotor, trimValue;
        if (sscanf(params, "%d %d", &trimMotor, &trimValue) == 2) {
          if (trimMotor >= 0 && trimMotor < 8) {
            if (trimValue >= -90 && trimValue <= 90) {
              servoSubtrim[trimMotor] = trimValue;
              Serial.print("Motor "); Serial.print(trimMotor); Serial.print(" subtrim set to ");
              if (trimValue >= 0) Serial.print("+");
              Serial.println(trimValue);
            } else {
              Serial.println("Subtrim value must be between -90 and +90");
            }
          } else {
            Serial.println("Invalid motor number (0-7)");
          }
        }
      }
      else if (strcmp(command_buffer, "pulse") == 0 || strncmp(command_buffer, "pulse ", 6) == 0) {
        // Servo pulse probe: jumper one servo's signal pin to PULSE_PROBE_PIN, then "pulse <channel>".
        // Compares what the code thinks it sends with what really comes out of the PCA9685.
        int ch = -1;
        sscanf(command_buffer + 5, "%d", &ch);
        pinMode(PULSE_PROBE_PIN, INPUT);
        uint32_t highSum = 0, periodSum = 0; int n = 0;
        for (int i = 0; i < 10; i++) {
          uint32_t hi = pulseIn(PULSE_PROBE_PIN, HIGH, 50000);
          uint32_t lo = pulseIn(PULSE_PROBE_PIN, LOW, 50000);
          if (hi > 0 && lo > 0) { highSum += hi; periodSum += hi + lo; n++; }
        }
        if (n == 0) {
          Serial.printf("[Pulse] no signal on GPIO %d. Check the jumper wire and that servos are not relaxed (send a pose first).\n", PULSE_PROBE_PIN);
        } else {
          float hiUs = (float)highSum / n, periodUs = (float)periodSum / n;
          Serial.printf("[Pulse] measured: pulse %.0f us, period %.0f us (%.1f Hz), %d samples\n", hiUs, periodUs, 1e6f / periodUs, n);
          if (ch >= 0 && ch < 8) {
            int a = constrain(currentServoAngles[ch] + servoSubtrim[ch], servoMinAngle[ch], servoMaxAngle[ch]);
            float expectUs = map(a, 0, 180, SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
            float errPct = (hiUs - expectUs) / expectUs * 100.0f;
            Serial.printf("[Pulse] channel %d at %d deg: code expects %.0f us, real is %.0f us (%+.1f%%)\n", ch, a, expectUs, hiUs, errPct);
            Serial.printf("[Pulse] period should be 20000 us. Suggested PCA9685_OSC_FREQ: %.0f\n",
                          (double)PCA9685_OSC_FREQ * 20000.0 / periodUs);
          } else {
            Serial.println("[Pulse] tip: \"pulse <channel>\" also compares with what the code expects.");
          }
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

#endif // SESAME_COMMAND_PROCESSOR_H


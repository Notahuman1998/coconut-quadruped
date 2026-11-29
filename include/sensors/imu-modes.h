#ifndef SESAME_IMU_MODES_H
#define SESAME_IMU_MODES_H

#include "mpu6050-driver.h"
#include "../movement-sequences.h"

#ifdef SESAME_SIMULATION
inline void runImuBalanceMode() {}
inline void runImuThreeLegBalanceMode() {}
inline void runImuTwoLegBalanceMode(bool isDiyMode = false) { (void)isDiyMode; }
inline void runImuStraightWalkMode(bool isDiyMode = false) { (void)isDiyMode; }
inline void runImuClimbMode() {}
inline void runImuRlTrainerMode() {}
inline void executeSmartSelfRighting() {}
inline void runSelfRightPrimitive(int primId) { (void)primId; }
#else

// ======================================================================
// --- 1. 4-LEG FULL PID SELF-BALANCING LOOP ("imu_balance") ---
// ======================================================================
inline void runImuBalanceMode() {
  if (!imuConnected) {
    Serial.println("[IMU] MPU6050 not connected.");
    currentCommand = "";
    return;
  }

  setFaceWithMode("thinking", FACE_ANIM_LOOP);
  setServoAngleSync(0, 135);  // R1 (Front-Right Hip)
  setServoAngleSync(1, 45);   // R2 (Rear-Right Hip)
  setServoAngleSync(2, 45);   // L1 (Front-Left Hip)
  setServoAngleSync(3, 135);  // L2 (Rear-Left Hip)

  float pitchIntegral = 0.0f;
  float rollIntegral  = 0.0f;
  float prevPitchErr  = 0.0f;
  float prevRollErr   = 0.0f;

  while (currentCommand == "imu_balance") {
    unsigned long frameStart = millis();
    readImuCalibrated();

    if (pidResetRequested) {
      pitchIntegral = 0.0f;
      rollIntegral  = 0.0f;
      prevPitchErr  = 0.0f;
      prevRollErr   = 0.0f;
      pidResetRequested = false;
    }

    float pitchErr = (fabsf(imuPitch) > pidDeadband) ? imuPitch : 0.0f;
    float rollErr  = (fabsf(imuRoll)  > pidDeadband) ? imuRoll  : 0.0f;

    float pPitch = pidKp * pitchErr;
    float pRoll  = pidKp * rollErr;

    pitchIntegral = constrain(pitchIntegral + pidKi * pitchErr, -40.0f, 40.0f);
    rollIntegral  = constrain(rollIntegral  + pidKi * rollErr,  -40.0f, 40.0f);

    float dPitch = pidKd * (pitchErr - prevPitchErr);
    float dRoll  = pidKd * (rollErr  - prevRollErr);
    prevPitchErr = pitchErr;
    prevRollErr  = rollErr;

    float uPitch = constrain(pPitch + pitchIntegral + dPitch, -45.0f, 45.0f);
    float uRoll  = constrain(pRoll  + rollIntegral  + dRoll,  -45.0f, 45.0f);

    lastPitchP   = pPitch;
    lastPitchI   = pitchIntegral;
    lastPitchD   = dPitch;
    lastPitchOut = uPitch;
    lastRollOut  = uRoll;

    float frExt = -uPitch - uRoll;
    float rrExt = +uPitch - uRoll;
    float flExt = -uPitch + uRoll;
    float rlExt = +uPitch + uRoll;

    int r3Angle = constrain((int)roundf(145.0f + frExt), 85, 180);
    int r4Angle = constrain((int)roundf(35.0f  - rrExt),  0,  95);
    int l3Angle = constrain((int)roundf(35.0f  - flExt),  0,  95);
    int l4Angle = constrain((int)roundf(145.0f + rlExt), 85, 180);

    setServoAngleSync(4, r4Angle);
    setServoAngleSync(5, r3Angle);
    setServoAngleSync(6, l3Angle);
    setServoAngleSync(7, l4Angle);

    if (!pressingCheck("imu_balance", 20)) return;
    unsigned long elapsed = millis() - frameStart;
    if (elapsed < 20) delay(20 - elapsed);
  }
}

// ======================================================================
// --- 2. 3-LEG TRIPOD PID BALANCE MODE (FOR BROKEN L3 FRONT-LEFT FOOT!) ---
// ======================================================================
inline void runImuThreeLegBalanceMode() {
  if (!imuConnected) {
    Serial.println("[IMU] MPU6050 not connected.");
    currentCommand = "";
    return;
  }

  Serial.println(F("[PID] Starting 3-Leg Tripod Balance Mode (R3 + L4 + R4 active, L3 PWM OFF)!"));
  setFaceWithMode("thinking", FACE_ANIM_LOOP);

  const int tripodTarget[8] = {
    166, // Ch 0: R1 (Front-Right Hip swung toward nose center to act as tricycle front leg!)
    35,  // Ch 1: R2 (Rear-Right Hip wide tripod base)
    80,  // Ch 2: L1 (Front-Left Hip tucked inward away from floor)
    132, // Ch 3: L2 (Rear-Left Hip wide tripod base)
    48,  // Ch 4: R4 (Rear-Right Foot slightly crouched to pull CoM away from missing FL corner!)
    155, // Ch 5: R3 (Front-Right Foot extended as primary front support)
    90,  // Ch 6: L3 (Broken Front-Left Foot - PWM disabled below)
    148  // Ch 7: L4 (Rear-Left Foot mid-stance support)
  };
  smoothMoveServosTo(tripodTarget, 420);
  disableServoChannel(6); // Cut PWM on broken L3 so it draws 0mA

  float pitchIntegral = 0.0f;
  float rollIntegral  = 0.0f;
  float prevPitchErr  = 0.0f;
  float prevRollErr   = 0.0f;

  while (currentCommand == "imu_3leg") {
    unsigned long frameStart = millis();
    readImuCalibrated();
    disableServoChannel(6);

    if (pidResetRequested) {
      pitchIntegral = 0.0f;
      rollIntegral  = 0.0f;
      prevPitchErr  = 0.0f;
      prevRollErr   = 0.0f;
      pidResetRequested = false;
    }

    float pitchErr = (fabsf(imuPitch) > pidDeadband) ? imuPitch : 0.0f;
    float rollErr  = (fabsf(imuRoll)  > pidDeadband) ? imuRoll  : 0.0f;

    float pPitch = pidKp * pitchErr;
    float pRoll  = pidKp * rollErr;

    pitchIntegral = constrain(pitchIntegral + pidKi * pitchErr, -35.0f, 35.0f);
    rollIntegral  = constrain(rollIntegral  + pidKi * rollErr,  -35.0f, 35.0f);

    float dPitch = pidKd * (pitchErr - prevPitchErr);
    float dRoll  = pidKd * (rollErr  - prevRollErr);
    prevPitchErr = pitchErr;
    prevRollErr  = rollErr;

    float uPitch = constrain(pPitch + pitchIntegral + dPitch, -45.0f, 45.0f);
    float uRoll  = constrain(pRoll  + rollIntegral  + dRoll,  -45.0f, 45.0f);

    lastPitchP   = pPitch;
    lastPitchI   = pitchIntegral;
    lastPitchD   = dPitch;
    lastPitchOut = uPitch;
    lastRollOut  = uRoll;

    float frExt = -1.15f * uPitch - 0.50f * uRoll;
    float rlExt = +0.95f * uPitch + 1.05f * uRoll;
    float rrExt = +0.95f * uPitch - 1.05f * uRoll;

    int r3Angle = constrain((int)roundf(155.0f + frExt), 85, 175);
    int l4Angle = constrain((int)roundf(148.0f + rlExt), 85, 175);
    int r4Angle = constrain((int)roundf(48.0f  - rrExt),  8,  95);
    int r1Angle = constrain((int)roundf(166.0f + 0.45f * uRoll), 135, 175);

    setServoAngleSync(0, r1Angle);
    setServoAngleSync(4, r4Angle);
    setServoAngleSync(5, r3Angle);
    setServoAngleSync(7, l4Angle);

    if (!pressingCheck("imu_3leg", 20)) return;
    unsigned long elapsed = millis() - frameStart;
    if (elapsed < 20) delay(20 - elapsed);
  }
}

// ======================================================================
// --- 3. 2-LEG DIAGONAL TIGHTROPE BALANCE (ON HEALTHY R3 + L4!) ---
// ======================================================================
inline void runImuTwoLegBalanceMode(bool isDiyMode) {
  if (!imuConnected) {
    Serial.println("[IMU] MPU6050 not connected.");
    currentCommand = "";
    return;
  }

  const char* expectedCmd = isDiyMode ? "imu_2leg_diy" : "imu_2leg";
  Serial.println(isDiyMode
    ? F("[PID] Starting 2-Leg Diagonal DIY Challenge on Healthy R3+L4 (User Gains)!")
    : F("[PID] Starting 2-Leg Diagonal Reference Demo on Healthy R3+L4!"));

  setFaceWithMode(isDiyMode ? "surprised" : "thinking", FACE_ANIM_LOOP);

  const int entryTarget[8] = {
    118, // Ch 0: R1 (Front-Right Hip - planted inward under CoM)
    45,  // Ch 1: R2 (Rear-Right Hip  - airborne counterweight)
    75,  // Ch 2: L1 (Front-Left Hip  - airborne counterweight)
    152, // Ch 3: L2 (Rear-Left Hip   - planted inward under CoM)
    55,  // Ch 4: R4 (Rear-Right Foot - LIFTED 55° in the air!)
    160, // Ch 5: R3 (Front-Right Foot - PLANTED with 20° knee flex)
    90,  // Ch 6: L3 (Broken Front-Left Foot - PWM disabled below)
    160  // Ch 7: L4 (Rear-Left Foot  - PLANTED with 20° knee flex)
  };
  smoothMoveServosTo(entryTarget, 450);
  disableServoChannel(6);

  float pitchIntegral = 0.0f;
  float rollIntegral  = 0.0f;
  float prevPitchErr  = 0.0f;
  float prevRollErr   = 0.0f;

  while (currentCommand == expectedCmd) {
    unsigned long frameStart = millis();
    readImuCalibrated();
    disableServoChannel(6);

    if (pidResetRequested) {
      pitchIntegral = 0.0f;
      rollIntegral  = 0.0f;
      prevPitchErr  = 0.0f;
      prevRollErr   = 0.0f;
      pidResetRequested = false;
    }

    const float activeKp = isDiyMode ? diyKp : 0.85f;
    const float activeKi = isDiyMode ? diyKi : 0.12f;
    const float activeKd = isDiyMode ? diyKd : 0.28f;
    const float activeDb = 0.8f;

    float pitchErr = (fabsf(imuPitch) > activeDb) ? imuPitch : 0.0f;
    float rollErr  = (fabsf(imuRoll)  > activeDb) ? imuRoll  : 0.0f;

    float pPitch = activeKp * pitchErr;
    float pRoll  = activeKp * rollErr;

    pitchIntegral = constrain(pitchIntegral + activeKi * pitchErr, -35.0f, 35.0f);
    rollIntegral  = constrain(rollIntegral  + activeKi * rollErr,  -35.0f, 35.0f);

    float dPitch = activeKd * (pitchErr - prevPitchErr);
    float dRoll  = activeKd * (rollErr  - prevRollErr);
    prevPitchErr = pitchErr;
    prevRollErr  = rollErr;

    float uPitch = constrain(pPitch + pitchIntegral + dPitch, -45.0f, 45.0f);
    float uRoll  = constrain(pRoll  + rollIntegral  + dRoll,  -45.0f, 45.0f);

    float diagOut = constrain(uPitch - uRoll + diyTrim, -45.0f, 45.0f);

    lastPitchP   = pPitch - pRoll;
    lastPitchI   = pitchIntegral - rollIntegral;
    lastPitchD   = dPitch - dRoll;
    lastPitchOut = diagOut;
    lastRollOut  = uRoll;

    float frExt = -uPitch - uRoll - 0.35f * diagOut;
    float rlExt = +uPitch + uRoll + 0.35f * diagOut;
    int r3Angle = constrain((int)roundf(160.0f + frExt), 115, 175);
    int l4Angle = constrain((int)roundf(160.0f + rlExt), 115, 175);

    int r1Angle = constrain((int)roundf(118.0f - 0.65f * diagOut),  70, 160);
    int l2Angle = constrain((int)roundf(152.0f + 0.65f * diagOut), 100, 175);

    int r2Angle = constrain((int)roundf(45.0f  + 0.70f * diagOut), 10,  95);
    int l1Angle = constrain((int)roundf(75.0f  - 0.70f * diagOut), 20, 125);
    int r4Angle = constrain((int)roundf(55.0f  - 1.05f * diagOut),  8,  90);

    setServoAngleSync(0, r1Angle);
    setServoAngleSync(1, r2Angle);
    setServoAngleSync(2, l1Angle);
    setServoAngleSync(3, l2Angle);
    setServoAngleSync(4, r4Angle);
    setServoAngleSync(5, r3Angle);
    setServoAngleSync(7, l4Angle);

    if (!pressingCheck(expectedCmd, 20)) break;
    unsigned long elapsed = millis() - frameStart;
    if (elapsed < 20) delay(20 - elapsed);
  }
}

// ======================================================================
// --- 4. PID STRAIGHT-LINE WALKING (GYRO YAW HEADING LOCK + STRIDE DIFF) ---
// ======================================================================
inline void runImuStraightWalkMode(bool isDiyMode) {
  if (!imuConnected) {
    Serial.println("[IMU] MPU6050 not connected.");
    currentCommand = "";
    return;
  }

  const char* expectedCmd = isDiyMode ? "imu_walk_diy" : "imu_walk";
  Serial.println(isDiyMode
    ? F("[PID] Starting Straight-Line Walk (User DIY Yaw Gains)!")
    : F("[PID] Starting Straight-Line Walk (Reference Tuned Yaw Lock)!"));

  setFaceWithMode("walk", FACE_ANIM_LOOP);

  // 1. Re-zero Gyro Bias while standing still (prevents thermal gyro drift from steering in a circle!)
  runStandPose(1);
  tareImuGyroBias();

  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  float phase = 0.0f;
  const float freqHz = 2.0f;
  float yawIntegral = 0.0f;
  int wrongSignFrames = 0;

  while (currentCommand == expectedCmd) {
    readImuCalibrated();

    if (pidResetRequested) {
      imuYaw = 0.0f;
      yawIntegral = 0.0f;
      wrongSignFrames = 0;
      pidResetRequested = false;
    }

    const float activeKp = isDiyMode ? walkDiyKp : 0.025f;
    const float activeKi = isDiyMode ? walkDiyKi : 0.002f;
    const float activeKd = isDiyMode ? walkDiyKd : 0.012f;

    // 1.5° heading deadband so tiny footstep rock doesn't cause over-steering
    float yawErr = (fabsf(imuYaw) > 1.5f) ? imuYaw : 0.0f;
    float pYaw = activeKp * yawErr;
    yawIntegral = constrain(yawIntegral + activeKi * yawErr, -0.25f, 0.25f);
    float dYaw = activeKd * (imuYawRate * 0.06f);

    // Clamp uSteer to ±0.32 so neither side EVER stops or reverses backward into a circle!
    float uSteer = constrain(walkSteerSign * (pYaw + yawIntegral + dYaw) + walkTrim, -0.32f, 0.32f);

    // Auto-detect inverted MPU6050 Z-axis mounting (positive feedback protection):
    // If |imuYaw| exceeds 18° and keeps growing in the same direction for >15 frames,
    // flip walkSteerSign automatically and re-lock heading to 0°!
    if (!isDiyMode && fabsf(imuYaw) > 18.0f && (imuYaw * imuYawRate) > 8.0f) {
      wrongSignFrames++;
      if (wrongSignFrames >= 15) {
        walkSteerSign = -walkSteerSign;
        imuYaw = 0.0f;
        yawIntegral = 0.0f;
        wrongSignFrames = 0;
        Serial.printf("[IMU-Walk] Auto-corrected steering sign to %+.0f\n", walkSteerSign);
      }
    } else if (fabsf(imuYaw) < 8.0f) {
      wrongSignFrames = 0;
    }

    // Both sides ALWAYS walk forward (0.68x to 1.30x stride) — never negative!
    lastLeftScale  = constrain(1.0f - uSteer, 0.68f, 1.30f);
    lastRightScale = constrain(1.0f + uSteer, 0.68f, 1.30f);
    const float dir[4] = {lastRightScale, lastLeftScale, lastRightScale, lastLeftScale};

    lastPitchP   = pYaw * 25.0f;
    lastPitchI   = yawIntegral * 25.0f;
    lastPitchD   = dYaw * 25.0f;
    lastPitchOut = uSteer * 30.0f;

    applyCpgFrame(phase, phi, dir, 30.0f, 46.0f, 0.0f);

    if (!pressingCheck(expectedCmd, 20)) break;
    phase += 2.0f * (float)M_PI * freqHz * 0.02f;
  }
  runStandPose(1);
}

// ======================================================================
// --- 5. CLOSED-LOOP IMU TERRAIN & SLOPE CLIMBER ("imu_climb") ---
// ======================================================================
inline void runImuClimbMode() {
  Serial.println(F("[IMU] Starting Closed-Loop Terrain & Slope Climber (imu_climb)!"));
  setFaceWithMode("angry", FACE_ANIM_LOOP);

  imuYaw = 0.0f;
  imuYawRate = 0.0f;
  lastImuReadUs = micros();

  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  const float hipBase[4]     = {135.0f, 45.0f, 45.0f, 135.0f};
  const float hipFwdSign[4]  = { +1.0f, -1.0f, +1.0f,  -1.0f};
  const float footGround[4]  = {180.0f,  0.0f,  0.0f, 180.0f};
  const float footLiftSign[4]= { -1.0f, +1.0f, +1.0f,  -1.0f};
  const uint8_t hipCh[4]     = {R1, L1, R2, L2};
  const uint8_t footCh[4]    = {R3, L3, R4, L4};

  float phase = 0.0f;
  const float freqHz = 1.65f;
  float pitchInt = 0.0f;

  while (currentCommand == "imu_climb") {
    unsigned long frameStart = millis();
    if (imuConnected) readImuCalibrated();

    float pitchErr = (fabsf(imuPitch) > 1.5f) ? imuPitch : 0.0f;
    float rollErr  = (fabsf(imuRoll)  > 1.5f) ? imuRoll  : 0.0f;
    pitchInt = constrain(pitchInt + 0.04f * pitchErr, -20.0f, 20.0f);

    float uPitch = constrain(0.65f * pitchErr + pitchInt, -32.0f, 32.0f);
    float uRoll  = constrain(0.65f * rollErr, -28.0f, 28.0f);

    float legCrouch[4];
    legCrouch[0] = constrain(12.0f + uPitch + uRoll, 0.0f, 45.0f);
    legCrouch[1] = constrain(12.0f + uPitch - uRoll, 0.0f, 45.0f);
    legCrouch[2] = constrain(12.0f - uPitch + uRoll, 0.0f, 45.0f);
    legCrouch[3] = constrain(12.0f - uPitch - uRoll, 0.0f, 45.0f);

    float hipSlopeLean = constrain(0.70f * uPitch, -20.0f, 20.0f);

    float uSteer = constrain(walkSteerSign * (0.040f * imuYaw + 0.015f * (imuYawRate * 0.08f)), -0.55f, 0.55f);
    lastLeftScale  = constrain(1.0f - uSteer, 0.35f, 1.45f);
    lastRightScale = constrain(1.0f + uSteer, 0.35f, 1.45f);
    const float dir[4] = {lastRightScale, lastLeftScale, lastRightScale, lastLeftScale};

    lastPitchP   = uPitch;
    lastPitchI   = pitchInt;
    lastPitchD   = uRoll;
    lastPitchOut = hipSlopeLean;

    for (int leg = 0; leg < 4; leg++) {
      float legPhase = phase + phi[leg];
      float hipSwing = dir[leg] * 38.0f * sinf(legPhase);
      int hipAngle = constrain((int)roundf(hipBase[leg] + hipFwdSign[leg] * (hipSwing + hipSlopeLean)), 10, 170);

      float c = cosf(legPhase);
      float lift = (c > 0.0f) ? (64.0f * c) : 0.0f;
      int footAngle = constrain((int)roundf(footGround[leg] + footLiftSign[leg] * (legCrouch[leg] + lift)), 0, 180);

      setServoAngleSync(hipCh[leg], hipAngle);
      setServoAngleSync(footCh[leg], footAngle);
    }

    if (!pressingCheck("imu_climb", 20)) break;
    phase += 2.0f * (float)M_PI * freqHz * 0.02f;
    unsigned long elapsed = millis() - frameStart;
    if (elapsed < 20) delay(20 - elapsed);
  }
  runStandPose(1);
}

// ======================================================================
// --- 6. ON-CHIP REINFORCEMENT LEARNING (Q-LEARNING) GAIT OPTIMIZER ("imu_rl") ---
// ======================================================================
inline void runImuRlTrainerMode() {
  if (!imuConnected) {
    currentCommand = "";
    return;
  }
  Serial.println(F("[RL] Starting On-Chip Q-Learning Gait Optimizer (imu_rl)!"));
  setFaceWithMode("thinking", FACE_ANIM_LOOP);

  const float actionFreq[RL_NUM_ACTIONS] = {1.5f, 1.8f, 2.1f, 2.3f, 2.6f, 2.0f};
  const float actionHip[RL_NUM_ACTIONS]  = {28.0f, 32.0f, 34.0f, 36.0f, 38.0f, 35.0f};
  const float actionLift[RL_NUM_ACTIONS] = {40.0f, 46.0f, 50.0f, 54.0f, 58.0f, 62.0f};

  const float phi[4] = {0.0f, (float)M_PI, (float)M_PI, 0.0f};
  float phase = 0.0f;

  while (currentCommand == "imu_rl") {
    if (rlEpisode < RL_NUM_ACTIONS) {
      rlCurrentAction = rlEpisode;
    } else if (random(0, 100) < 20) {
      rlCurrentAction = random(0, RL_NUM_ACTIONS);
    } else {
      rlCurrentAction = rlBestAction;
    }

    float freqHz  = actionFreq[rlCurrentAction];
    float hipAmp  = actionHip[rlCurrentAction];
    float liftAmp = actionLift[rlCurrentAction];

    imuYaw = 0.0f;
    lastImuReadUs = micros();
    float sumTiltWobble = 0.0f;
    float sumVibShock   = 0.0f;
    const int epFrames  = 55;

    for (int f = 0; f < epFrames && currentCommand == "imu_rl"; f++) {
      unsigned long frameStart = millis();
      readImuCalibrated();

      sumTiltWobble += (fabsf(imuPitch) + fabsf(imuRoll));
      sumVibShock   += fabsf(imuGForce - 1.0f);

      float uSteer = constrain(walkSteerSign * (0.035f * imuYaw), -0.45f, 0.45f);
      lastLeftScale  = constrain(1.0f - uSteer, 0.4f, 1.4f);
      lastRightScale = constrain(1.0f + uSteer, 0.4f, 1.4f);
      const float dir[4] = {lastRightScale, lastLeftScale, lastRightScale, lastLeftScale};

      applyCpgFrame(phase, phi, dir, hipAmp, liftAmp, 0.0f);

      if (!pressingCheck("imu_rl", 20)) return;
      phase += 2.0f * (float)M_PI * freqHz * 0.02f;
      unsigned long elapsed = millis() - frameStart;
      if (elapsed < 20) delay(20 - elapsed);
    }

    float avgWobble = sumTiltWobble / epFrames;
    float avgVib    = sumVibShock / epFrames;
    float yawDrift  = fabsf(imuYaw);
    float speedBonus = (freqHz * hipAmp) * 0.22f;

    rlLastReward = constrain(82.0f + speedBonus - 2.6f * avgWobble - 35.0f * avgVib - 1.4f * yawDrift, 5.0f, 100.0f);

    const float alpha = 0.45f;
    rlQTable[rlCurrentAction] = rlQTable[rlCurrentAction] + alpha * (rlLastReward - rlQTable[rlCurrentAction]);
    rlEpisode++;

    int bestIdx = 0;
    for (int a = 1; a < RL_NUM_ACTIONS; a++) {
      if (rlQTable[a] > rlQTable[bestIdx]) bestIdx = a;
    }
    rlBestAction = bestIdx;

    lastPitchP   = (float)(rlCurrentAction + 1);
    lastPitchI   = (float)(rlBestAction + 1);
    lastPitchD   = rlLastReward;
    lastPitchOut = rlQTable[rlBestAction];

    Serial.printf("[RL] Ep #%d | Action #%d (%.1fHz, Lift=%.0f°) -> Reward=%.1f | Best Action=#%d (Q=%.1f)\n",
                  rlEpisode, rlCurrentAction + 1, freqHz, liftAmp, rlLastReward, rlBestAction + 1, rlQTable[rlBestAction]);
  }
  runStandPose(1);
}

// ======================================================================
// --- 7. CLOSED-LOOP IMU SELF-RIGHTING SOLVER & 4-PRIMITIVE TESTER ---
// ======================================================================
inline float measureSettledTilt(int waitMs = 180) {
  delayWithFace(waitMs);
  for (int i = 0; i < 6; i++) {
    readImuCalibrated();
    delay(10);
  }
  return imuTiltDeg;
}

inline float runSingleLeverPrimitive(int primId) {
  readImuCalibrated();
  float startTilt = imuTiltDeg;

  if (primId == 1) {
    const int prep[8] = {180, 0, 0, 180, 0, 180, 170, 10};
    smoothMoveServosTo(prep, 260);
    const int mid[8]  = {180, 0, 0, 180, 0, 180, 90, 90};
    smoothMoveServosTo(mid, 180);
    float midTilt = measureSettledTilt(80);
    if (midTilt > startTilt + 18.0f) return midTilt;
    setServoAngleSync(L3, 0);   setServoAngleSync(L4, 180);
    setServoAngleSync(L1, 45);  setServoAngleSync(L2, 135);
    setServoAngleSync(R1, 135); setServoAngleSync(R2, 45);
  }
  else if (primId == 2) {
    const int prep[8] = {135, 45, 0, 180, 0, 180, 175, 5};
    smoothMoveServosTo(prep, 280);
    setServoAngleSync(L1, 90);  setServoAngleSync(L2, 90);
    delayWithFace(220);
    float midTilt = measureSettledTilt(80);
    if (midTilt < 55.0f) {
      smoothMoveServosTo(STAND_POSE, 220);   // STAND_POSE: config.h
    }
  }
  else if (primId == 3) {
    const int prep[8] = {180, 0, 0, 180, 170, 10, 0, 180};
    smoothMoveServosTo(prep, 260);
    const int mid[8]  = {180, 0, 0, 180, 90, 90, 0, 180};
    smoothMoveServosTo(mid, 180);
    float midTilt = measureSettledTilt(80);
    if (midTilt > startTilt + 18.0f) return midTilt;
    setServoAngleSync(R3, 180); setServoAngleSync(R4, 0);
    setServoAngleSync(R1, 135); setServoAngleSync(R2, 45);
    setServoAngleSync(L1, 45);  setServoAngleSync(L2, 135);
  }
  else if (primId == 4) {
    const int prep[8] = {180, 0, 45, 135, 175, 5, 0, 180};
    smoothMoveServosTo(prep, 280);
    setServoAngleSync(R1, 90);  setServoAngleSync(R2, 90);
    delayWithFace(220);
    float midTilt = measureSettledTilt(80);
    if (midTilt < 55.0f) {
      smoothMoveServosTo(STAND_POSE, 220);   // STAND_POSE: config.h
    }
  }

  float endTilt = measureSettledTilt(240);
  return endTilt;
}

inline void executeSmartSelfRighting() {
  readImuCalibrated();
  float initTilt = imuTiltDeg;
  Serial.printf("[SelfRight] Closed-Loop Auto-Probe started (Initial True Tilt = %.1f°)\n", initTilt);
  setFaceWithMode("angry", FACE_ANIM_LOOP);

  String report = "Init:" + String(initTilt, 0) + "°";
  int bestPrim = 1;
  float bestTilt = initTilt;

  int order[4] = {1, 2, 3, 4};
  if (imuRoll > 0.0f) {
    order[0] = 3; order[1] = 4; order[2] = 1; order[3] = 2;
  }

  for (int i = 0; i < 4; i++) {
    int p = order[i];
    float tAfter = runSingleLeverPrimitive(p);
    report += " | P" + String(p) + ":" + String(tAfter, 0) + "°";
    Serial.printf("  -> Primitive P%d resulted in Tilt = %.1f°\n", p, tAfter);

    if (tAfter < bestTilt) {
      bestTilt = tAfter;
      bestPrim = p;
    }
    if (tAfter < 35.0f) {
      smoothMoveServosTo(STAND_POSE, 280);   // STAND_POSE: config.h
      srDiagnosticReport = "✅ UPRIGHT via P" + String(p) + "! (" + report + ")";
      Serial.println("[SelfRight] " + srDiagnosticReport);
      setFaceWithMode("happy", FACE_ANIM_ONCE);
      enterIdle();
      return;
    }
  }

  srDiagnosticReport = "Best was P" + String(bestPrim) + " (" + String(bestTilt, 0) + "°) | " + report;
  Serial.println("[SelfRight] " + srDiagnosticReport);
  enterIdle();
}

inline void runSelfRightPrimitive(int primId) {
  if (!imuConnected) return;
  readImuCalibrated();
  float before = imuTiltDeg;
  float after  = runSingleLeverPrimitive(primId);
  if (after < 35.0f) {
    smoothMoveServosTo(STAND_POSE, 260);   // STAND_POSE: config.h
    srDiagnosticReport = "✅ P" + String(primId) + " SUCCEEDED! Tilt: " + String(before, 0) + "° -> " + String(after, 0) + "°";
  } else {
    srDiagnosticReport = "P" + String(primId) + " Result: Tilt " + String(before, 0) + "° -> " + String(after, 0) + "° (Delta " + String(after - before, 0) + "°)";
  }
  Serial.println("[SelfRight Test] " + srDiagnosticReport);
}

#endif // SESAME_SIMULATION

#endif // SESAME_IMU_MODES_H

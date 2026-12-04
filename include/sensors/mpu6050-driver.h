#ifndef SESAME_MPU6050_DRIVER_H
#define SESAME_MPU6050_DRIVER_H

#include <Arduino.h>
#include <math.h>
#include "../config.h"

// ============================================================================
// --- SHARED IMU, PID & RL TELEMETRY GLOBALS ---
// ============================================================================

// Tunable 4-Leg / 3-Leg PID Gains & Deadband (shared with Web UI /api/imu & /api/pid)
float pidKp = 0.35f;        // Proportional gain (instant reaction to current tilt)
float pidKi = 0.08f;        // Integral gain (accumulates error to hold level on slopes)
float pidKd = 0.12f;        // Derivative gain (damping / shock absorber against overshoot)
float pidDeadband = 2.5f;   // Flat-surface deadband in degrees

// Tunable 2-Leg Diagonal Tightrope DIY Challenge Gains (Starts at 0 so user tunes from scratch!)
float diyKp = 0.00f;        // User's DIY Proportional gain for 2-leg tightrope
float diyKi = 0.00f;        // User's DIY Integral gain for 2-leg tightrope
float diyKd = 0.00f;        // User's DIY Derivative gain for 2-leg tightrope
float diyTrim = 0.0f;       // Center-of-Mass diagonal trim (-25° to +25°) for battery offset

// Tunable Straight-Line Walking Yaw Heading PID (Reference Demo + DIY Sandbox!)
float walkDiyKp = 0.00f;    // User's DIY Yaw Heading Proportional gain (Starts at 0!)
float walkDiyKi = 0.00f;    // User's DIY Yaw Heading Integral gain
float walkDiyKd = 0.00f;    // User's DIY Yaw Heading Derivative gain
float walkTrim  = 0.00f;    // Static Left/Right stride bias (-0.50 to +0.50)
float walkSteerSign = 1.0f; // +1.0 or -1.0 in case MPU6050 chip is mounted upside-down
float lastLeftScale  = 1.0f;
float lastRightScale = 1.0f;

// Live PID diagnostic terms for real-time educational visualization
float lastPitchP = 0.0f;
float lastPitchI = 0.0f;
float lastPitchD = 0.0f;
float lastPitchOut = 0.0f;
float lastRollOut = 0.0f;
bool pidResetRequested = false;

// --- Live IMU Noise Reduction & Sensor-Fusion Filter Controls ---
float imuRawPitch    = 0.0f;  // Unfiltered raw accelerometer Pitch (shows footstep vibration!)
float imuRawRoll     = 0.0f;  // Unfiltered raw accelerometer Roll
float imuFilterAlpha = 0.92f; // Complementary filter weight (0.00 = Raw Accel, 0.92 = Gyro+Accel Fusion)
uint8_t imuDlpfMode  = 5;     // MPU6050 Register 0x1A DLPF: 0=260Hz(Raw), 2=94Hz, 3=44Hz, 4=21Hz, 5=10Hz, 6=5Hz

// --- On-Chip Reinforcement Learning (Q-Learning Gait Optimizer) Telemetry ---
#define RL_NUM_ACTIONS 6
float rlQTable[RL_NUM_ACTIONS] = {50.0f, 50.0f, 50.0f, 50.0f, 50.0f, 50.0f};
int rlEpisode = 0;
int rlCurrentAction = 0;
int rlBestAction = 0;
float rlLastReward = 0.0f;
float imuTiltDeg = 0.0f;
String srDiagnosticReport = "Ready (Tap a lever test or tip robot)";

#ifdef SESAME_SIMULATION
inline void initImu() {}
inline void updateImuReactions() {}
inline void calibrateImuLevel() {}
inline void tareImuGyroBias() {}
inline void setImuDlpfMode(uint8_t mode) { (void)mode; }
bool imuConnected = false;
float imuPitch = 0.0f;
float imuRoll = 0.0f;
float imuYaw = 0.0f;
float imuYawRate = 0.0f;
float imuGForce = 1.0f;
float imuTempC = 25.0f;
#else

#include <Wire.h>

// ============================================================================
// --- MPU6050 6-AXIS I2C HARDWARE DRIVER & 3D ORIENTATION ESTIMATOR ---
// ============================================================================
#define MPU6050_ADDR_DEFAULT     0x68
#define MPU6050_ADDR_ALT         0x69
#define MPU6050_REG_PWR_MGMT_1   0x6B
#define MPU6050_REG_CONFIG       0x1A
#define MPU6050_REG_ACCEL_XOUT_H 0x3B

uint8_t mpuAddr = MPU6050_ADDR_DEFAULT;
bool imuConnected = false;

// Live calibrated orientation (degrees relative to flat standing pose)
float imuPitch = 0.0f;      // Forward / Backward tilt error e_pitch(t) in degrees
float imuRoll = 0.0f;       // Left / Right tilt error e_roll(t) in degrees
float imuYaw = 0.0f;        // Integrated Z-axis Yaw Heading angle (degrees, 0° = Straight Ahead)
float imuYawRate = 0.0f;    // Vertical-axis Yaw angular velocity (deg/s)
float imuGForce = 1.0f;     // Total acceleration in g (1.00g = stationary on table)
float imuGyroMag = 0.0f;    // Angular velocity magnitude (deg/s)
float imuTempC = 25.0f;     // MPU6050 silicon temperature (C)

// Saved baseline gravity vector & gyro zero-rate bias when standing still
float baseAx = 0.0f;
float baseAy = 0.0f;
float baseAz = 1.0f;

// Current (low-passed) unit gravity vector in sensor frame, used for true 3D tilt (0..180°)
float gNowX = 0.0f;
float gNowY = 0.0f;
float gNowZ = 1.0f;

float baseGx = 0.0f;
float baseGy = 0.0f;
float baseGz = 0.0f;
float lastRawGx = 0.0f;
float lastRawGy = 0.0f;
float lastRawGz = 0.0f;
unsigned long lastImuReadUs = 0;

inline bool probeMpuAddress(uint8_t addr) {
  Wire.beginTransmission(addr);
  return (Wire.endTransmission() == 0);
}

inline bool readImuRawVectors(float &ax, float &ay, float &az) {
  if (!imuConnected) return false;

  Wire.beginTransmission(mpuAddr);
  Wire.write(MPU6050_REG_ACCEL_XOUT_H);
  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom(mpuAddr, (uint8_t)14) < 14) return false;

  int16_t rawAx = (Wire.read() << 8) | Wire.read();
  int16_t rawAy = (Wire.read() << 8) | Wire.read();
  int16_t rawAz = (Wire.read() << 8) | Wire.read();
  int16_t rawTemp = (Wire.read() << 8) | Wire.read();
  int16_t rawGx = (Wire.read() << 8) | Wire.read();
  int16_t rawGy = (Wire.read() << 8) | Wire.read();
  int16_t rawGz = (Wire.read() << 8) | Wire.read();

  // +-2g sensitivity = 16384 LSB/g | +-250 deg/s sensitivity = 131 LSB/(deg/s)
  ax = rawAx / 16384.0f;
  ay = rawAy / 16384.0f;
  az = rawAz / 16384.0f;

  lastRawGx = rawGx / 131.0f;
  lastRawGy = rawGy / 131.0f;
  lastRawGz = rawGz / 131.0f;

  imuTempC = (rawTemp / 340.0f) + 36.53f;
  imuGForce = sqrtf(ax * ax + ay * ay + az * az);
  imuGyroMag = sqrtf(lastRawGx * lastRawGx + lastRawGy * lastRawGy + lastRawGz * lastRawGz);
  return true;
}

inline void setImuDlpfMode(uint8_t mode) {
  if (mode > 6) mode = 5;
  imuDlpfMode = mode;
  if (!imuConnected) return;
  Wire.beginTransmission(mpuAddr);
  Wire.write(MPU6050_REG_CONFIG);
  Wire.write(imuDlpfMode);
  Wire.endTransmission();
  Serial.printf("[IMU] Hardware DLPF (0x1A) set to mode %u\n", imuDlpfMode);
}

inline bool readImuCalibrated() {
  float ax, ay, az;
  if (!readImuRawVectors(ax, ay, az)) return false;

  unsigned long nowUs = micros();
  float dt = (lastImuReadUs > 0) ? ((nowUs - lastImuReadUs) * 1e-6f) : 0.02f;
  lastImuReadUs = nowUs;
  if (dt <= 0.0f || dt > 0.25f) dt = 0.02f;

  // 1. Raw Unfiltered Accelerometer Angles (sensitive to linear footstep vibration)
  float deltaX = constrain(ax - baseAx, -1.0f, 1.0f);
  float deltaY = constrain(ay - baseAy, -1.0f, 1.0f);

  imuRawPitch = asinf(deltaX) * (180.0f / PI);
  imuRawRoll  = asinf(deltaY) * (180.0f / PI);

  // 2. Calibrated Gyro Angular Rates (deg/s)
  float gxCorr = lastRawGx - baseGx;
  float gyCorr = lastRawGy - baseGy;
  float gzCorr = lastRawGz - baseGz;

  // 3. Sensor Fusion: Complementary Filter + Footstep Linear-Impact Gating
  //    During foot impacts (|gForce - 1.0g| > 0.22g), linear acceleration corrupts
  //    the accelerometer angle, so we automatically boost alpha to 0.985 to trust
  //    the gyroscope until the footstep shock settles!
  float alpha = constrain(imuFilterAlpha, 0.0f, 0.985f);
  if (fabsf(imuGForce - 1.0f) > 0.22f && alpha > 0.50f) {
    alpha = 0.985f;
  }

  // Integrate gyro rate (sign-matched to pitch/roll axes) and blend with accelerometer gravity
  float pitchGyroStep = -gyCorr * dt;
  float rollGyroStep  =  gxCorr * dt;
  imuPitch = alpha * (imuPitch + pitchGyroStep) + (1.0f - alpha) * imuRawPitch;
  imuRoll  = alpha * (imuRoll  + rollGyroStep)  + (1.0f - alpha) * imuRawRoll;

  // 4. True 3D Tilt Angle (0..180°) = angle between current gravity and calibrated standing gravity.
  float aNorm = sqrtf(ax * ax + ay * ay + az * az);
  if (aNorm > 0.2f) {
    gNowX = 0.7f * gNowX + 0.3f * (ax / aNorm);
    gNowY = 0.7f * gNowY + 0.3f * (ay / aNorm);
    gNowZ = 0.7f * gNowZ + 0.3f * (az / aNorm);
    float gn = sqrtf(gNowX * gNowX + gNowY * gNowY + gNowZ * gNowZ);
    if (gn > 0.01f) { gNowX /= gn; gNowY /= gn; gNowZ /= gn; }
    float c = constrain(gNowX * baseAx + gNowY * baseAy + gNowZ * baseAz, -1.0f, 1.0f);
    imuTiltDeg = acosf(c) * (180.0f / PI);
  }

  // 5. Orientation-independent vertical Yaw turning rate (deg/s)
  float rawYawRate = gxCorr * baseAx + gyCorr * baseAy + gzCorr * baseAz;
  imuYawRate = 0.75f * imuYawRate + 0.25f * rawYawRate;

  // Deadzone of 0.8 deg/s rejects stationary MEMS thermal whisper so heading stays locked at 0.0°
  if (fabsf(imuYawRate) > 0.8f) {
    imuYaw += imuYawRate * dt;
  }
  return true;
}

// Fast 150ms gyro-only zero bias tare (called right before Straight-Line Walk so thermal drift is 0!)
inline void tareImuGyroBias() {
  if (!imuConnected) return;
  float sumGx = 0.0f, sumGy = 0.0f, sumGz = 0.0f;
  int count = 0;
  for (int i = 0; i < 20; i++) {
    float ax, ay, az;
    if (readImuRawVectors(ax, ay, az)) {
      sumGx += lastRawGx;
      sumGy += lastRawGy;
      sumGz += lastRawGz;
      count++;
    }
    delay(5);
  }
  if (count > 0) {
    baseGx = sumGx / count;
    baseGy = sumGy / count;
    baseGz = sumGz / count;
  }
  imuYaw = 0.0f;
  imuYawRate = 0.0f;
  lastImuReadUs = micros();
}

inline void calibrateImuLevel() {
  if (!imuConnected) return;

  Serial.println("[IMU] Calibrating flat reference & gyro bias (keep robot still for 0.4s)...");
  delay(150);

  float sumX = 0.0f, sumY = 0.0f, sumZ = 0.0f;
  float sumGx = 0.0f, sumGy = 0.0f, sumGz = 0.0f;
  int count = 0;
  for (int i = 0; i < 35; i++) {
    float ax, ay, az;
    if (readImuRawVectors(ax, ay, az)) {
      sumX += ax;
      sumY += ay;
      sumZ += az;
      sumGx += lastRawGx;
      sumGy += lastRawGy;
      sumGz += lastRawGz;
      count++;
    }
    delay(6);
  }

  if (count > 0) {
    baseAx = sumX / count;
    baseAy = sumY / count;
    baseAz = sumZ / count;
    float gNorm = sqrtf(baseAx * baseAx + baseAy * baseAy + baseAz * baseAz);
    if (gNorm > 0.1f) {
      baseAx /= gNorm;
      baseAy /= gNorm;
      baseAz /= gNorm;
    }
    baseGx = sumGx / count;
    baseGy = sumGy / count;
    baseGz = sumGz / count;
    imuPitch = 0.0f;
    imuRoll = 0.0f;
    imuYaw = 0.0f;
    imuYawRate = 0.0f;
    gNowX = baseAx;
    gNowY = baseAy;
    gNowZ = baseAz;
    imuTiltDeg = 0.0f;
    lastImuReadUs = micros();
    pidResetRequested = true;
    Serial.printf("[IMU] Calibrated! Gravity=(%.2f, %.2f, %.2f) GyroBias=(%.2f, %.2f, %.2f) -> Pitch/Roll/Yaw = 0.0\n",
                  baseAx, baseAy, baseAz, baseGx, baseGy, baseGz);
  }
}

inline void initImu() {
  if (probeMpuAddress(MPU6050_ADDR_DEFAULT)) {
    mpuAddr = MPU6050_ADDR_DEFAULT;
    imuConnected = true;
  } else if (probeMpuAddress(MPU6050_ADDR_ALT)) {
    mpuAddr = MPU6050_ADDR_ALT;
    imuConnected = true;
  } else {
    imuConnected = false;
    Serial.println("[IMU] No MPU6050 detected at 0x68/0x69 (continuing without IMU).");
    return;
  }

  Wire.beginTransmission(mpuAddr);
  Wire.write(MPU6050_REG_PWR_MGMT_1);
  Wire.write(0x00);
  Wire.endTransmission();

  setImuDlpfMode(imuDlpfMode);

  delay(30);
  calibrateImuLevel();
}

void runStandPose(int face);   // movements/static-poses.h (a later header)

// Reflexes when the robot is dropped. Polls the tilt sensor every 50 ms.
//   SHOCK_ABSORBER_ACTIVE 1 (config.h 6b): falling -> bend all 4 knees at once (landing gear);
//        calm again for 300 ms (or 3 s have passed) -> glide back to stand;
//        a violent hit (> SHOCK_HARD_HIT_G) still cuts the power, so the gears can turn freely.
//   SHOCK_ABSORBER_ACTIVE 0: falling or hard hit -> servos go limp.
inline void updateImuReactions() {
  if (!imuConnected) return;
  static unsigned long lastPoll = 0;
  if (millis() - lastPoll < 50) return;
  lastPoll = millis();
  readImuCalibrated();

#if SHOCK_ABSORBER_ACTIVE
  static unsigned long crouchedSinceMs = 0;    // 0 = knees are not bent by the shock absorber
  static uint8_t calmPolls = 0;
  if (crouchedSinceMs != 0) {
    if (imuGForce > SHOCK_HARD_HIT_G) {        // violent hit: let go, do not fight it
      crouchedSinceMs = 0;
      relaxServos();
      Serial.println(F("[Shock] hard hit: servos limp"));
      return;
    }
    calmPolls = (fabsf(imuGForce - 1.0f) < SHOCK_CALM_G) ? calmPolls + 1 : 0;
    if (currentCommand != "" || calmPolls >= 6 || millis() - crouchedSinceMs > 3000) {
      crouchedSinceMs = 0;
      if (currentCommand == "") runStandPose(1);   // a glide (a new command stands up first anyway)
    }
    return;
  }
  // Falling while idle and powered: bend the knees NOW (no time for a glide in the air).
  if (currentCommand == "" && !servosRelaxed && imuGForce < SHOCK_FREEFALL_G) {
    static const int8_t footSign[4] = {+1, -1, +1, -1};          // R4, R3, L3, L4: + = foot lifts
    static const uint8_t foot[4] = {R4, R3, L3, L4};
    for (int i = 0; i < 4; i++) {
      int lift = constrain(SHOCK_CROUCH_LIFT, 0, 55);
      setServoAngleSync(foot[i], STAND_POSE[foot[i]] + footSign[i] * lift);
    }
    crouchedSinceMs = millis();
    calmPolls = 0;
    setFaceWithMode("surprised", FACE_ANIM_ONCE);
    Serial.println(F("[Shock] free fall: knees bent"));
  }
#else
  // Hardware protection only: dropped (< 0.35 g) or hit hard (> 2.6 g) while idle -> cut the power
  // so the gears are not fighting the impact.
  if (currentCommand == "" && (imuGForce < 0.35f || imuGForce > 2.60f)) {
    relaxServos();
    setFaceWithMode("surprised", FACE_ANIM_ONCE);
  }
#endif
}

#endif // SESAME_SIMULATION

#endif // SESAME_MPU6050_DRIVER_H

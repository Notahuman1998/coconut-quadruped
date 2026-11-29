#ifndef SESAME_IMU_SENSOR_H
#define SESAME_IMU_SENSOR_H

// ============================================================================
// --- SESAME ROBOT SENSOR SUBSYSTEM (MODULAR UMBRELLA HEADER) ---
// ============================================================================
// All sensor drivers and closed-loop sensor modes live inside include/sensors/:
//   1. sensors/mpu6050-driver.h : I2C MPU6050 driver, 3D tilt/yaw math & drop safety
//   2. sensors/imu-modes.h      : 4-Leg/3-Leg/2-Leg PID, Yaw Walk, Climb, RL & Self-Right
// ============================================================================

#include "sensors/mpu6050-driver.h"
#include "sensors/imu-modes.h"

#endif // SESAME_IMU_SENSOR_H

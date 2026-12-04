# 📡 Sesame Robot — Sensor Subsystem (`include/sensors/`)

This directory houses all hardware sensor drivers and closed-loop sensor control modes for **Sesame Robot**.

---

## 📁 Current Files in `include/sensors/`

1. **[`mpu6050-driver.h`](mpu6050-driver.h)**
   * Low-level I2C register driver (`0x68` / `0x69`) for the **MPU6050 6-Axis IMU** (3-Axis Accelerometer + 3-Axis Gyroscope + Silicon Thermometer).
   * Computes calibrated Pitch (`imuPitch`), Roll (`imuRoll`), integrated Gyro Yaw Heading (`imuYaw`), True 3D Tilt from Upright (`imuTiltDeg`, `0°–180°`), and total G-Force (`imuGForce`).
   * Includes [`updateImuReactions()`](mpu6050-driver.h) the drop reflex. With `SHOCK_ABSORBER_ACTIVE 1` (config.h 6b) it bends all 4 knees when the robot is dropped and stands up when calm; a violent hit (`> SHOCK_HARD_HIT_G`) cuts the servo PWM (`relaxServos()`). With `0` it cuts the PWM on any drop (`< 0.35g`) or hard impact (`> 2.6g`).
2. **[`imu-modes.h`](imu-modes.h)**
   * All closed-loop IMU behaviors and learning labs:
     * `runImuBalanceMode()` (`imu_balance`) — 4-Leg Full PID Self-Balancing
     * `runImuThreeLegBalanceMode()` (`imu_3leg`) — 3-Leg Tripod PID Balance (with broken `L3` disabled)
     * `runImuTwoLegBalanceMode()` (`imu_2leg` / `imu_2leg_diy`) — 2-Leg Diagonal Tightrope Challenge (on healthy `R3 + L4`)
     * `runImuStraightWalkMode()` (`imu_walk` / `imu_walk_diy`) — Gyro Yaw Lock Straight-Line Walking
     * `runImuClimbMode()` (`imu_climb`) — Closed-Loop Terrain & Slope Climber
     * `runImuRlTrainerMode()` (`imu_rl`) — On-Chip Tabular Q-Learning Auto-Gait Optimizer
     * `executeSmartSelfRighting()` (`imu_recover`, `sr_1`–`sr_4`) — Closed-Loop 3D Tilt Self-Righting Solver

---

3. **[`mic-inmp441.h`](mic-inmp441.h)**
   * I2S driver for the **INMP441 digital microphone** (XIAO S3: SCK = D0, WS = D1, SD = D3, L/R → GND).
   * A background task on core 0 keeps `micLevelDb` (loudness), `micFloorDb` (room noise) and a burst counter up to date.
4. **[`sound-commands.h`](sound-commands.h)**
   * Turns a group of loud bursts into a robot command (table in `config.h` section 8) — only while the robot stands still.

## 🔌 Shared I2C Bus Map (`SDA = D4`, `SCL = D5` (XIAO S3: GPIO 5 / 6))

All I2C sensors share the same 4 wires (`3.3V`, `GND`, `SDA`, `SCL`) with the PCA9685 and OLED:

| I2C Address | Device | Status | Purpose |
| :--- | :--- | :--- | :--- |
| **`0x3C`** | **SSD1306 128×64 OLED** | ✅ Installed | Animated robot facial expressions |
| **`0x40`** | **PCA9685 16-Ch PWM** | ✅ Installed | Drives Servos `0–7` (`580–2320 µs` safe limits) |
| **`0x68` / `0x69`** | **MPU6050 6-Axis IMU** | ✅ Installed | Pitch, Roll, Yaw, 3D Tilt, G-Force |
| **`0x29`** | **VL53L0X / VL53L1X ToF Laser** | 💡 Future Add-on | Millimeter-accurate obstacle & cliff detection (`20–2000 mm`) |
| **`0x73`** | **PAJ7620U2 Gesture Sensor** | 💡 Future Add-on | Recognizes 9 hand gestures in mid-air (Up, Down, Left, Right, Wave) |
| **`0x5A`** | **MPR121 12-Ch Touch Sensor** | 💡 Future Add-on | Copper-tape pet touch pads on head, chin, and back |

### How to Add a New Sensor
1. Create a new header in this folder (e.g., `include/sensors/tof-sensor.h`).
2. Do **not** call `Wire.begin()` inside your new sensor's init function (since `initServos()` already initializes `Wire.begin(I2C_SDA, I2C_SCL)`).
3. Include your new header inside [`include/imu-sensor.h`](../imu-sensor.h) (or directly in [`src/main.cpp`](../../src/main.cpp)).

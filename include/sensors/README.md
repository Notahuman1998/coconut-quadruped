# Sensors (`include/sensors/`)

The sensor drivers for the robot, and the modes that use them to balance, walk straight and get back up.

## Files

[`mpu6050-driver.h`](mpu6050-driver.h) reads the MPU6050 IMU over I2C (`0x68` / `0x69`): a 3-axis accelerometer, a 3-axis gyroscope and a thermometer.

- It calculates calibrated pitch (`imuPitch`), roll (`imuRoll`), heading from the gyro (`imuYaw`), tilt from upright (`imuTiltDeg`, `0°` to `180°`) and total g-force (`imuGForce`).
- `updateImuReactions()` is the drop reflex. With `SHOCK_ABSORBER_ACTIVE 1` (`config.h` 6b) the robot bends all 4 knees when it is dropped and stands up when things are calm. A violent hit (`> SHOCK_HARD_HIT_G`) cuts the servo PWM with `relaxServos()`. With `0`, any drop (`< 0.35g`) or hard impact (`> 2.6g`) cuts the PWM.

[`imu-modes.h`](imu-modes.h) has the modes that react to the IMU:

| Function | Command | What it does |
| :--- | :--- | :--- |
| `runImuBalanceMode()` | `imu_balance` | Balances on 4 legs with full PID |
| `runImuThreeLegBalanceMode()` | `imu_3leg` | Balances on 3 legs with PID, with the broken `L3` switched off |
| `runImuTwoLegBalanceMode()` | `imu_2leg` / `imu_2leg_diy` | Tries to balance on 2 diagonal legs (the healthy `R3 + L4`) |
| `runImuStraightWalkMode()` | `imu_walk` / `imu_walk_diy` | Walks in a straight line by holding the gyro heading |
| `runImuClimbMode()` | `imu_climb` | Climbs slopes and rough ground |
| `runImuRlTrainerMode()` | `imu_rl` | Tunes its own gait on the chip with tabular Q-learning |
| `executeSmartSelfRighting()` | `imu_recover`, `sr_1` to `sr_4` | Gets back up after a fall, using the measured tilt |

[`mic-inmp441.h`](mic-inmp441.h) is the I2S driver for the INMP441 microphone (XIAO S3: SCK = D0, WS = D1, SD = D3, L/R → GND). A background task on core 0 keeps `micLevelDb` (loudness), `micFloorDb` (room noise) and a burst counter up to date.

[`sound-commands.h`](sound-commands.h) turns a group of loud bursts into a robot command, using the table in `config.h` section 8. It only listens while the robot stands still.

## The shared I2C bus

`SDA = D4`, `SCL = D5` (GPIO 5 and 6 on the XIAO S3). The I2C sensors share the same 4 wires (`3.3V`, `GND`, `SDA`, `SCL`) with the PCA9685 and the OLED.

| Address | Device | Status | What it's for |
| :--- | :--- | :--- | :--- |
| `0x3C` | SSD1306 128×64 OLED | Installed | The robot's face |
| `0x40` | PCA9685 16-channel PWM | Installed | Drives servos `0` to `7` (safe limits `580` to `2320 µs`) |
| `0x68` / `0x69` | MPU6050 6-axis IMU | Installed | Pitch, roll, yaw, tilt, g-force |
| `0x29` | VL53L0X / VL53L1X ToF laser | Maybe later | Finds obstacles and edges to the millimetre (`20` to `2000 mm`) |
| `0x73` | PAJ7620U2 gesture sensor | Maybe later | Recognises 9 hand gestures (up, down, left, right, wave and others) |
| `0x5A` | MPR121 12-channel touch sensor | Maybe later | Copper-tape touch pads on the head, chin and back |

## Adding a sensor

1. Make a new header in this folder, for example `include/sensors/tof-sensor.h`.
2. Don't call `Wire.begin()` in its init function. `initServos()` already calls `Wire.begin(I2C_SDA, I2C_SCL)`.
3. Include your header in [`include/imu-sensor.h`](../imu-sensor.h), or directly in [`src/main.cpp`](../../src/main.cpp).

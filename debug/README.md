# 🛠️ Sesame Robot — Complete Engineering Debug Log & Root-Cause Postmortems

This document chronicles **every hardware, electrical, firmware, memory, and kinematic problem** encountered from the very beginning of building **Sesame Robot**, the exact physical/software root cause behind each bug, and the engineering solution we implemented.

---

## 📋 Quick Index of All 12 Problems & Solutions

| # | Problem / Symptom | Category | Root Cause | Solution Implemented |
| :- | :--- | :--- | :--- | :--- |
| **1** | **Servos `R4` (1st) and `L3` (2nd) burned out / stopped working** | ⚡ Electrical / PWM | Original firmware used `732–2929 µs` and later `500–2400 µs`. Only `R4` and `L3` stand at `0°` (`500 µs`), which drives cheap 9g `SG90/MG90S` gears past their internal plastic hard-stop, causing continuous `700 mA` stall burnout. | Narrowed pulse limits to **`580–2320 µs`** in [`include/config.h`](../include/config.h), added `relaxServos()` after Rest/Dead, and added **3-Leg Tripod Balance (`imu_3leg`)** with `L3` PWM disabled. |
| **2** | **Seeed Studio XIAO ESP32C3 had no Serial Monitor output & I2C OLED broke PCA9685** | 🔌 MCU / I2C Bus | XIAO ESP32C3 uses native USB-CDC (`ARDUINO_USB_CDC_ON_BOOT=1` required), and `Adafruit_SSD1306::begin()` re-initialized `Wire` on default ESP32 pins (`21/22`), wiping out the PCA9685 I2C bus on `GPIO6/GPIO7`. | Added USB-CDC flags in [`platformio.ini`](../platformio.ini), auto-detected `SDA=6, SCL=7`, and passed `periphBegin = false` to `display.begin()` in [`include/face-display.h`](../include/face-display.h). |
| **3** | **Compilation failed on `#include "faces.h"` & missing OLED animations** | 💻 Firmware Build | Original repo renamed `faces.h` to `face-bitmaps.h` and had duplicate `enum FaceAnimMode` declarations. | Fixed include to `#include "face-bitmaps.h"` and added `#ifndef FACE_ANIM_MODE_DEFINED` guards. |
| **4** | **Captive Portal (`192.168.4.1`) suddenly loaded a 100% Blank White Page** | 🧠 ESP32 RAM Heap | `server.send(200, "text/html", index_html)` implicitly copied the `>65 KB` `PROGMEM` HTML string into a single contiguous `String` on the ESP32 heap, which failed silently and returned `0 bytes`. | Replaced with **Zero-Heap Chunked PROGMEM Streaming** (`2 KB` chunks directly from Flash) in [`include/network-manager.h`](../include/network-manager.h). |
| **5** | **Explosive Jump & 4-Leg PID Balance twisted the back legs opposite to the front legs** | 🦿 Joint Polarity | Sesame's 4 foot servos are mounted **diagonally** (`R3 & L4`: `180° = Down`, `L3 & R4`: `0° = Down`), NOT Left-vs-Right! Grouping `R3/R4` vs `L3/L4` made the rear legs pull up while the front legs pushed down. | Corrected all jump, CPG, and PID loops to use true diagonal foot polarity (`R3 & L4 = 180° Down`, `L3 & R4 = 0° Down`). |
| **6** | **Robot slammed its belly hard onto the desk in `Rest` / `Dead` / `Swim` poses** | 🔋 Mechanical / Battery | Commanding `setServoAngle(..., 90)` in one step folded all 4 feet at maximum servo speed (`0.1s/60°`), dropping the heavy battery compartment in free-fall. | Added a **50Hz Cosine Ease-In-Out Interpolation Engine** ([`smoothMoveServosTo()`](../include/movements/movement-common.h)) over `750–800 ms` + immediate `relaxServos()` touchdown cutoff. |
| **7** | **Servos stayed hot & drained batteries fast when standing still** | 🔋 Power / Thermal | Servos continued drawing holding current (`200–400 mA`) indefinitely while idle, and the ESP32 + OLED never slept. | Added **2-Stage Power Saving**: 30s auto-relax (`pca9685.setPWM(ch, 0, 0)`) and 15-min Deep Sleep (`pca9685.sleep()` + `SSD1306_DISPLAYOFF` + `esp_deep_sleep_start()`). |
| **8** | **Keyframed walking was jerky, shook the chassis, and slipped in place** | 🌊 Locomotion Math | Discrete `setServoAngle()` + `delay(200)` steps teleported servos at max velocity and slammed the brakes at each keyframe. | Built a **50Hz Sinusoidal CPG (Central Pattern Generator)** (`20 ms` frames) with a $90^\circ$ phase shift ($\text{Hip} = \sin\phi$, $\text{Foot} = \max(0, \cos\phi)$). |
| **9** | **Robot drifted left or right over long distances during open-loop walking** | 🧭 Control Theory | Hobby servo speed variations and floor friction asymmetries cause inevitable heading drift without compass/gyro feedback. | Added **3D Gravity-Projected Gyro Yaw Rate ($\omega_z$) Integration + Yaw PID Straight-Line Walk (`imu_walk`)** that scales Left vs. Right stride lengths at 50Hz. |
| **10** | **Automatic Tip-Over Self-Righting vaulted the robot upside-down or waved feet in place ("Windshield Wiper" bug)** | 📐 3D Kinematics | 1) Moving floor feet to `90°` vaulted the chassis onto its back. 2) Waving floor feet while floor hips were at `90°` rotated the feet *parallel to the table* like windshield wipers (because the foot hinge axis rotates with the hip!). 3) `asin(ax)` read `0°` both upright AND upside-down (`180°`). | 1) Computed true 3D tilt $\theta_{\text{tilt}} = \arccos(\hat{g}_{\text{now}} \cdot \hat{g}_{\text{base}}) \in [0^\circ, 180^\circ]$. 2) Locked floor hips parallel to the spine (`0°/180°`) before sweeping feet. 3) Added a **4-Primitive Closed-Loop Solver** (`P1–P4`). |
| **11** | **Active Free-Fall "Shock Absorber" risked stripping servo gears on repeated drops** *(2026-12-07: the active version is back as a setting, `SHOCK_ABSORBER_ACTIVE`; the servo failures were torn solder joints, so this risk is unproven, not disproven)* | ⚙️ Gearbox Mechanics | Keeping hobby servos actively energized (`PWM ON`) while a falling robot hits the table back-drives the `180:1` gearbox against the spinning motor, shearing gear teeth. | Replaced active mid-air stiffening with an **Instant Limp Safety Cutoff (`relaxServos()`)** on drop (`<0.35g`) or impact (`>2.6g`) so gears back-drive freely with zero motor resistance. |
| **12** | **Monolithic `main.cpp`, `movement-sequences.h`, and `imu-sensor.h` became too large to navigate** | 🗂️ Software Architecture | Single-file headers grew past `1,000+` lines as new gaits, PID labs, and RL modes were added. | Refactored into modular folders: [`include/movements/`](../include/movements/) (`movement-common.h`, `static-poses.h`, `dynamic-gaits.h`) and [`include/sensors/`](../include/sensors/) (`mpu6050-driver.h`, `imu-modes.h`). |
| **13** | **XIAO ESP32C3 randomly resets during aggressive moves even with 2 separate power supplies** | ⚡ Ground Bounce / Short | 1) Loose XIAO board bouncing into PCA9685 exposed pins. 2) `writeMicroseconds()` turned ON all 8 servo pulses at the exact same microsecond (`tick = 0`), causing a `4A` Ground Bounce spike ($\Delta V_{\text{GND}} = I \times R_{\text{wire}}$) on the shared `GND` wire. | 1) Added **PCA9685 Phase-Staggered PWM ([`writePhaseStaggeredUs()`](../include/servo-controller.h))** (`450 ticks` / `2.2 ms` offset per channel) so only 1 servo turns on at a time. 2) Tape/mount the XIAO & use Star-Ground wiring. |

---

## 🔬 Detailed Postmortems & Engineering Explanations

### 1. Why Specifically `R4` (First) and `L3` (Second) Burned Out
* **What Happened:** Two servos died at different points in the project: first **`R4` (Rear-Right Foot)**, and later **`L3` (Front-Left Foot)**.
* **Root Cause #1 (The Original `732–2929 µs` Pulse Range):**
  * The original author's firmware attached servos with `servos[i].attach(pin, 732, 2929)`. Standard MG90S/SG90 servos hit their physical `180°` internal stop at `~2400 µs`. Sending `2929 µs` forced the motor against its internal stop at 100% stall power.
* **Root Cause #2 (The `0° = 500 µs` Stand-Pose Asymmetry):**
  * Even after switching to `500–2400 µs`, why did **`R4` and `L3`** still fail while `R3` and `L4` survived?
  * Because in every `Stand`, `Walk`, and `Balance` pose:
    * `R3` and `L4` stand at **`180°`** (`2400 µs`).
    * **`R4` and `L3` are the ONLY two servos on the robot that stand at `0°` (`500 µs`)!**
  * On many cheap 9g `SG90` / `MG90S` servos, `500 µs` (`0°`) commands the horn slightly past its internal `0°` plastic end-stop (or presses the 3D-printed leg against the hip bracket at `~560 µs`). Because the servo never physically reaches `500 µs`, its internal H-bridge stays locked at **100% stall current (`600–800 mA`)** the entire time the robot is standing!
* **Our Fix:**
  * Changed `SERVO_MIN_PULSE_US` to **`580 µs`** and `SERVO_MAX_PULSE_US` to **`2320 µs`** in [`include/config.h`](../include/config.h). That `80 µs` (`~6°`) safety margin is invisible to the eye (`<1.5 mm` at the foot tip) but completely eliminates endpoint stalling on `L3` and `R4`.
  * Added [`disableServoChannel(6)`](../include/servo-controller.h) and built **3-Leg Tripod PID Balance (`imu_3leg`)** + updated **2-Leg Diagonal Balance (`imu_2leg`)** to use healthy `R3 + L4` so the robot can still balance on 3 legs or 2 legs even while `L3` is broken!

---

### 2. Seeed Studio XIAO ESP32C3 USB-CDC & Shared I2C Bus Conflict (`0x40` + `0x3C` + `0x68`)
* **What Happened:** When migrating from a standard ESP32 DevKit to the **Seeed Studio XIAO ESP32C3** with a **PCA9685 16-Channel PWM driver (`0x40`)**, **SSD1306 OLED (`0x3C`)**, and **MPU6050 IMU (`0x68`)**, the Serial Monitor was dead and initializing the OLED caused the servos to stop responding.
* **Root Cause:**
  1. The ESP32-C3 uses a built-in native USB controller instead of an external CP2102 UART bridge; without `-DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`, `Serial.print()` goes to hardware UART pins instead of the USB-C cable.
  2. Calling `display.begin(SSD1306_SWITCHCAPVCC, 0x3C)` defaults to `periphBegin = true`, which calls `Wire.begin()` a second time with default pins, resetting the I2C peripheral after `initServos()` already configured `Wire.begin(6, 7)`.
* **Our Fix:**
  * Added the USB-CDC build flags in [`platformio.ini`](../platformio.ini) and passed `periphBegin = false` in [`include/face-display.h`](../include/face-display.h):
    ```cpp
    display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, true, false);
    ```

---

### 3. The 68 KB Blank Captive Portal Bug (ESP32 Heap Fragmentation)
* **What Happened:** After adding new UI tabs to [`include/captive-portal.h`](../include/captive-portal.h), opening `http://192.168.4.1` on an iPhone or laptop suddenly showed a completely blank white screen (`Content-Length: 0`).
* **Root Cause:**
  * `WebServer::send(200, "text/html", index_html)` converts `const char index_html[] PROGMEM` into an Arduino `String` in dynamic RAM (`heap`).
  * Once `index_html` exceeded `~65 KB`, the ESP32 had enough *total* free RAM (`~140 KB`), but did not have a single **contiguous** `68 KB` block of unfragmented heap while Wi-Fi SoftAP buffers were active. `String` allocation failed silently and sent an empty response.
* **Our Fix:**
  * Rewrote [`handleRoot()`](../include/network-manager.h) to stream `index_html` directly from Flash (`PROGMEM`) in `2048-byte` stack chunks using `client.write_P()`, reducing dynamic RAM usage for serving the web page to **0 bytes**.

---

### 4. The "Windshield Wiper" 3D Kinematic Trap in Self-Righting Recovery
* **What Happened:** When Sesame tipped $90^\circ$ onto its Left or Right side, waving the floor-side feet (`L3/L4` or `R3/R4`) while the hips were near `90°` just moved the feet back and forth without lifting the body at all.
* **Root Cause:**
  * Each Foot servo (`R3, R4, L3, L4`) is mounted on the end of a Hip servo horn (`R1, R2, L1, L2`), so **the Foot servo's hinge axis rotates whenever the Hip rotates!**
  * When a Floor Hip is at **`90°`** (pointing sideways into the table), the Foot's rotation axis also points straight into the table. Rotating the Foot servo simply sweeps the leg forward and backward *parallel to the table* like a windshield wiper — generating **zero vertical roll torque**.
  * Furthermore, `asin(ax - baseAx)` returns `0°` both when standing upright (`0°`) AND when flipped completely upside-down (`180°`).
* **Our Fix:**
  1. Computed the true 3D angle from upright (`0°–180°`) via the dot product $\theta_{\text{tilt}} = \arccos(\hat{g}_{\text{now}} \cdot \hat{g}_{\text{base}})$.
  2. Before sweeping the Floor Feet (`P1` / `P3`), the Floor Hips are locked at **`0° / 180°` (parallel to the robot's spine)** so the Foot hinge axes align with the Roll axis and push perpendicular into the table!
  3. Added Hip-Snap levers (`P2` / `P4`) and an interactive 4-Primitive Diagnostic Tester in the `⚖️ PID` tab.

---

### 5. Protecting Servos from Drop Impact & Rest Lowering Stress
* **What Happened:**
  1. Rapidly folding feet to `90°` in `Rest` caused the battery compartment to slam onto the desk.
  2. Conversely, keeping servos stiff (`PWM ON`) during a fall or after `Rest` touchdown transfers impact shock and table pressure directly into the tiny `180:1` servo gears.
* **Our Fix:**
  * **For `Rest` & `Dead` Poses:** Smoothly lower the legs along a 50Hz cosine curve ($s = \frac{1-\cos(\pi t)}{2}$) over `750–800 ms` (moving *with* gravity), and then **`120 ms` after touchdown automatically call `relaxServos()` (`PWM OFF -> 0 mA`)** so the servos go completely limp once the belly is on the table.
  * **For Accidental Drops (`<0.35g`) or Hard Impacts (`>2.6g`):** [`updateImuReactions()`](../include/sensors/mpu6050-driver.h) immediately calls `relaxServos()` so the motors go limp before impact rather than fighting the collision.

---

## ⚖️ 6. Servo Load & Torque Calculator (How to Size Your Robot & LiPo Safely)

When enlarging the robot's base or choosing a LiPo battery, use this exact physics model to guarantee your **4 Foot Servos (`R3, R4, L3, L4`)** never overload or strip gears:

### A. Why Only the 4 Foot Servos Carry Gravity Load
* **Hip Servos (`R1, R2, L1, L2`):** Rotate horizontally around a vertical axis ($\text{gravity torque} \approx 0$). They only fight floor friction.
* **Foot Servos (`R3, R4, L3, L4`):** Hold up **100% of the robot's total weight ($M_{\text{total}}$)**.

### B. The Exact Torque Equation Per Foot Servo
Let:
* $M_{\text{total}}$ = Total mass of the robot including chassis, 8 servos, PCB, and LiPo battery (in **grams**)
* $N_{\text{legs}}$ = Number of feet touching the ground at the hardest moment:
  * **$N_{\text{legs}} = 4$** during 4-Leg Standing / 4-Leg PID Balance
  * **$N_{\text{legs}} = 3$** during Crawl Gait / 3-Leg Tripod Balance
  * **$N_{\text{legs}} = 2$** during Trot Gait / 2-Leg Diagonal Balance / Pushups
* $L_{\text{foot}}$ = Length of the lower leg from the Foot servo screw to the toe tip ($\approx \mathbf{4.5\text{ cm}}$ on Sesame)
* $\alpha$ = Knee bend angle measured from **straight vertical down** ($\alpha \approx 15^\circ$ when standing tall at `175°/5°`; $\alpha \approx 65^\circ$ in a deep crouch; $\alpha = 90^\circ$ horizontal):

$$\tau_{\text{servo}} = \left(\frac{M_{\text{total}}}{N_{\text{legs}}}\right) \times L_{\text{foot}} \times \sin(\alpha) \quad [\text{in g}\cdot\text{cm}]$$

### C. Safe Continuous Torque Limits (35%–40% of Stall Rating)
Never run hobby servos above **40% of their datasheet stall torque** for more than a few seconds, or the internal motor brushes overheat:
* **SG90 (9g Plastic Gear, `1.6 kg·cm` stall @ 5V):** Safe continuous torque = **`550 g·cm`** (`0.55 kg·cm`)
* **MG90S (13g Metal Gear, `2.2 kg·cm` stall @ 5V):** Safe continuous torque = **`800 g·cm`** (`0.80 kg·cm`)

### D. Maximum Safe Total Robot Weight ($M_{\text{total}}$) Lookup Table ($L_{\text{foot}} = 4.5\text{ cm}$)

| Locomotion / Pose Mode | Legs Supporting Weight ($N_{\text{legs}}$) | Knee Angle from Vertical ($\alpha$) | Horizontal Lever Arm ($L_{\text{foot}}\sin\alpha$) | Max Safe Robot Weight (**SG90 Plastic**) | Max Safe Robot Weight (**MG90S Metal**) |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **4-Leg Tall Stand / Walk** | $4\text{ legs}$ | $20^\circ$ (`~165°/15°`) | $1.54\text{ cm}$ | **$\le 1,400\text{ g}$** (Very Safe) | **$\le 2,000\text{ g}$** (Very Safe) |
| **Trot Gait / 3-Leg Balance (Tall)** | $2\text{–}3\text{ legs}$ | $25^\circ$ (`~160°/20°`) | $1.90\text{ cm}$ | **$\le 580\text{ g}$** | **$\le 840\text{ g}$** |
| **2-Leg Diagonal Balance (20° Flex)** | $2\text{ legs}$ | $25^\circ$ (`~160°/20°`) | $1.90\text{ cm}$ | **$\le 550\text{ g}$** | **$\le 800\text{ g}$** |
| **Deep Crouch / Lion Stalk / Pushup** | $2\text{–}4\text{ legs}$ | $65^\circ$ (`~115°/65°`) | $4.08\text{ cm}$ | **$\le 270\text{ g}$ (2 legs) / $540\text{ g}$ (4 legs)** | **$\le 390\text{ g}$ (2 legs) / $780\text{ g}$ (4 legs)** |


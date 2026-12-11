# 🤖 Sesame Robot ("Coconut")

> **Credit:** Coconut is my build of the open-source [Sesame Robot](https://github.com/dorianborian/sesame-robot) by dorianborian, extended with emotion moves, Bluetooth gamepad control and property tests. Licensed under [Apache-2.0](LICENSE), like the original.

> **New here? Read [START_HERE.md](START_HERE.md) first.** It takes you from parts to a standing, waving robot in 9 short steps. This README is the full manual.
>
> **Make moves and map the controller without code:** open `http://192.168.4.1/studio` (code: `include/studio/`).

An expressive, 8-Degrees-of-Freedom (8-DOF) quadruped robot controller running on a **Seeed XIAO ESP32-S3** using the Arduino framework in **PlatformIO**. 

Sesame features animated OLED facial expressions, coordinated gaits and poses, an offline Captive Portal web dashboard (**"Warm Cozy Studio"**), REST APIs for Python / AI integration, and Bluetooth gamepad control.

---

## 🌟 Key Features

* **8-DOF Quadruped Kinematics:** Coordinated multi-servo gaits (Creep Walk, Diagonal Trot, Moonwalk, Prowl Sneak, Puppy Hop, Wiggle, and Dance).
* **Animated OLED Face:** 128×64 I2C SSD1306 display acting as an emotional face with multi-frame expressions (Happy, Cute, Thinking, Angry, Sleepy, Surprised, etc.).
* **Warm Cozy Studio Web Dashboard:** Zero-install mobile web app served directly from ESP32 flash (`PROGMEM`) via a DNS Captive Portal.
* **REST & Serial API:** Full HTTP endpoints and USB Serial CLI for controlling locomotion and facial expressions from external Python scripts, ROS, or AI vision systems.
* **Gamepad & Touch Support:** Tactile mobile controller with haptic feedback, plus plug-and-play Bluetooth gamepad support (Xbox, PlayStation, etc.).
* **Subtrim Joint Calibration:** Individual software servo angle offsets to calibrate physical horn alignments without taking the robot apart.
* **Low-Power / Cool Operation:** Dynamic Wi-Fi TX power throttling and non-blocking RTOS idling to keep the ESP32 cool and power-efficient.
* **📍 "Come Here" Wi-Fi Homing:** Press a button on the phone page (or the handheld controller) and Coconut spin-scans the Wi-Fi signal strength to find you and walks over.
* **🎤 Sound Commands:** An INMP441 microphone counts claps / shouted syllables while the robot stands still: `BACK-PACK` → backpack fold, `WALK-WALK-WALK` → walk, `HEY-CO-CO-NUT` → Coconut Party.

---

## 🛠️ Hardware & Pinout

### 0. Boards
| Role | Board | Set in |
| :--- | :--- | :--- |
| Robot brain | **Seeed XIAO ESP32-S3** (8 MB flash + 8 MB PSRAM) | `platformio.ini` → `[env:esp32dev]`, names in `config.h` section 1 |
| Handheld controller (optional) | **Adafruit HUZZAH32 Feather** + 0.96" I2C OLED + button | `platformio.ini` → `[env:controller]` |

All GPIO numbers below live in [`include/config.h`](include/config.h) (section 3 for the robot, section 9 for the controller).

### 0b. XIAO ESP32-S3 Robot Pin Map
| XIAO pad | GPIO | Used for |
| :--- | :--- | :--- |
| D0 | 1 | INMP441 mic **SCK** |
| D1 | 2 | INMP441 mic **WS** |
| D3 | 4 | INMP441 mic **SD** |
| D4 | 5 | **I2C SDA** — PCA9685 (0x40), OLED (0x3C), MPU6050 (0x68) |
| D5 | 6 | **I2C SCL** |
| D8 | 7 | reserved: TTP223 touch sensor |
| D9 | 8 | reserved: PAM8302 speaker amp **SD** (enable) |
| D10 | 9 | reserved: audio out → 1 kΩ + 10 nF → PAM8302 **A+** |
| BAT+/BAT− (back) | — | 3.7 V LiPo for the brain only (servos have their own 5–6 V converter; **tie the grounds together**) |

INMP441: `VDD → 3V3`, `GND → GND`, `L/R → GND`. Never feed it 5 V.

### 1. Direct-GPIO Servo Pins (only if `USE_PCA9685` is commented out)

| Servo Joint | Label | ESP32 GPIO | Description |
| :--- | :--- | :--- | :--- |
| **S0** | `R1` | **GPIO 33** | Front-Right Hip (Yaw) |
| **S1** | `R2` | **GPIO 25** | Rear-Right Hip (Yaw) |
| **S2** | `L1` | **GPIO 26** | Front-Left Hip (Yaw) |
| **S3** | `L2` | **GPIO 27** | Rear-Left Hip (Yaw) |
| **S4** | `R4` | **GPIO 19** | Rear-Right Foot (Lift/Pitch) |
| **S5** | `R3` | **GPIO 18** | Front-Right Foot (Lift/Pitch) |
| **S6** | `L3` | **GPIO 5** | Front-Left Foot (Lift/Pitch) |
| **S7** | `L4` | **GPIO 17** | Rear-Left Foot (Lift/Pitch) |

> **Note:** By default the 8 servos are driven by a **PCA9685** board over I2C (channels 0–7). The table above only applies when `USE_PCA9685` in `config.h` is commented out. Other pinouts (Distro Board V1/V2/V3, Lolin S2 Mini) are listed in [`include/config.h`](include/config.h) section 3c.

### 2. OLED Display (I2C)
* **SDA / SCL:** the shared I2C bus (XIAO S3: D4 / D5)
* **I2C Address:** `0x3C`
* **Driver:** `Adafruit_SSD1306` + `Adafruit_GFX` (128×64)
* Serial command `i2c` lists every device on the bus; `pca` checks the servo driver.

### 3. Power Architecture (⚠️ Important)
* **ESP32:** Powered via USB (5V) or regulated 5V buck converter into `VIN`.
* **Servos:** Must be powered by a **dedicated 5V / 6V power source** (e.g. 5V 3A–5A UBEC or buck converter). **Never power 8 servos directly from the ESP32's onboard 3.3V or 5V regulator pin**, as this will overheat the regulator and cause brownout crashes.
* **Common Ground:** Connect the ground (`GND`) of the external servo power supply directly to the ESP32 `GND`.
* **Two supplies (current setup):** brain on a 3.7 V LiPo (XIAO BAT pads), servos on their own 5 V converter, grounds tied. If you ever go back to one converter, put a Schottky diode (SS14) in series to the XIAO 5V pin and a 470–1000 µF capacitor after it so servo spikes can't reset the brain.

---

## 📁 Codebase Structure

**The full map is [CODE_MAP.md](CODE_MAP.md)**: how the code runs, what every folder is for, naming patterns, and an "I want to change… → file + name" table. It is checked against the code by `python3 tools/check_code_map.py`, so it stays true. In short:

```
Sesame_Robot/
├── src/main.cpp          robot: setup(), loop()
├── include/config.h      ★ every setting in one place
├── include/…             robot firmware, one folder per job (movements, sensors, gamepad, studio…)
├── src/controller_atech/ Atech controller firmware      ├── tools/   crash counter, 3D simulator, map checker
├── lib/atech_drivers/    Atech module drivers            ├── learn/   quiz + explainers
├── arcade/               laptop game                     ├── extras/  parked add-ons
└── START_HERE.md · CODE_MAP.md · CHANGELOG.md · debug/README.md
```

---

## 📱 Web Controller: "Warm Cozy Studio"

When you connect your phone or laptop to the robot's Wi-Fi network, the Captive Portal opens automatically (or navigate to `http://192.168.4.1` or `http://sesame-robot.local`).

* **Default Wi-Fi SSID:** `Coconut_Controller`
* **Default Password:** the `AP_PASS` value in `include/config.h` (change it before you share your robot)

### Web App Tabs
1. **🕹️ Steer:** Tactile D-Pad (Forward, Backward, Left, Right, Emergency Stop), quick shortcuts (Stand, Rest, Pack, Coconut Party, Army Crawl, Sprinkler…), the **📍 Come Here** card (live signal, arrive target, last scan) and the **🎤 Sound Commands** card (live mic level, burst counter, on/off).
2. **🐾 Poses:** Categorized into:
   * *Friendly & Expressive:* Stand, Rest, Wave, Dance, Cute, Bow, Swim, Point.
   * *Playful & Energetic:* Pushup, Worm, Shake, Shrug, Crab Walk, Freaky, Play Dead.
   * *Dynamic Gaits & Grooves:* Diagonal Trot, Moonwalk, Prowl Sneak, Tail Wiggle, Body Twist, Puppy Hop.
3. **🎭 Faces:** Real-time OLED expression triggers (Happy, Love, Sleepy, Pleading, Surprised, Thinking, Excited, Confused, Feisty, Chatty, Blink).
4. **⚙️ Studio:** Wi-Fi provisioning (join home network), real-time 8-servo joint trim calibration sliders, motion speed/delay settings, and color theme picker.

---

## 🏃 Gaits & Movement Reference

| Command | Function | Description |
| :--- | :--- | :--- |
| `forward` | `runWalkPose()` | Steady forward creep walk. |
| `backward` | `runWalkBackward()` | Reverse creep walk. |
| `left` / `right` | `runTurnLeft()` / `runTurnRight()` | Pivot turning in place. |
| `lion` | `runLionSprintGait()` | **50Hz CPG:** Low predator crouch & coil followed by an accelerating rotary gallop ($1.2\text{ Hz} \to 3.4\text{ Hz}$). |
| `cpg_trot` | `runCpgTrotGait()` | **50Hz CPG:** Ultra-smooth sinusoidal diagonal trot. |
| `spin_left` | `runSpinLeft()` | **50Hz CPG:** True zero-radius counter-clockwise rotation around body center $(0,0)$. |
| `spin_right` | `runSpinRight()` | **50Hz CPG:** True zero-radius clockwise rotation around body center $(0,0)$. |
| `vortex` | `runVortexSpin()` | **50Hz CPG:** Accelerating cyclone spin around body center. |
| `trot` | `runTrotGait()` | Fast 2-beat diagonal pair trot (`FR+RL` and `FL+RR`). |
| `bound` | `runBoundGait()` | Cheetah/bunny bound gait (`FR+FL` front pair vs `RR+RL` rear pair). |
| `pace` | `runPaceGait()` | Camel/bear ipsilateral pace gait (`FR+RR` right side vs `FL+RL` left side). |
| `crawl` | `runCrawlGait()` | 4-beat high-clearance static wave terrain crawl (`RL -> FL -> RR -> FR`). |
| `strafe_left` | `runStrafeLeft()` | Omnidirectional sideways translation left. |
| `strafe_right` | `runStrafeRight()` | Omnidirectional sideways translation right. |
| `balance` | `runBalancePose()` | 3-Axis Spot-style Pitch, Roll, and Yaw torso gimbal showcase. |
| `moonwalk` | `runMoonwalk()` | Smooth backward gliding dance. |
| `prowl` | `runProwlGait()` | Low stealth crouch creep. |
| `wiggle` | `runWigglePose()` | Play-bow with happy puppy butt & tail waggle. |
| `twist` | `runTwistPose()` | Rhythmic body roll & torso twist. |
| `bounce` | `runBouncePose()` | Excited 4-legged pronk hop onto toes. |
| `happy` · `sad` · `angry` · `scared` · `love` · `curious` · `sleepy` · `surprised` · `shy` | `runHappyPose()` … (`include/movements/emotions.h`) | **Emotion moves**: a face plus a short body performance (bounces and a wagging bottom, a slow sigh, stomping, trembling, swaying, a head tilt, nodding off, a startled look). Each is a table of keyframes, played as slow glides. `shy` is yours to write. Also in the Poses tab, and alive mode picks some at random. |
| `party` | `runPartyGait()` | **🥥 Coconut Party:** bounce → spin left → hip shimmy → spin right → butt wiggle → bow (×2). The "Hey Coconut" fun gait. |
| `army_crawl` | `runArmyCrawlGait()` | **50Hz CPG:** low belly crawl, body 32° down, short careful steps. |
| `ripple` | `runRippleGait()` | **50Hz CPG:** one leg at a time (FR → RR → FL → RL) with a sharp lift pulse. |
| `tiptoe` | `runTiptoeGait()` | **50Hz CPG:** tiny quick sneaky steps at 3.4 Hz. |
| `limp` | `runLimpGait()` | Comedy injured-puppy limp: rear-left leg barely moves, body dips when it bears weight. |
| `zombie` | `runZombieGait()` | Slow 0.8 Hz lurch, nose down, uneven timing, random freezes. |
| `salsa` | `runSalsaGait()` | In-place dance: body rolls left/right on the beat with hip twists, accent every 3rd beat. |
| `sprinkler` | `runSprinklerDance()` | Six clicky turn steps right with pauses, then one smooth spin back left (×2). |
| `come` | `runComeHomeMode()` | **📍 Wi-Fi homing:** spin-scan the signal of the phone/controller, walk toward the strongest heading, repeat until arrived. |
| `stand` | `runStandPose(1)` | Return to default neutral standing posture. |
| `rest` | `runRestPose()` | Lie down flat (all servos at 90°). |

---

## 📐 Robotics Theory: DH Parameters, Kinematics & Gait Generation

If you are studying robotics, here is how **coordinate frames, Denavit-Hartenberg (DH) tables, Forward/Inverse Kinematics, and Central Pattern Generators (CPG)** connect directly to Sesame Robot's code.

> **Interactive version:** open `http://192.168.4.1/studio` → **📐 Kinematics**. Move one leg's joints (forward) or drag where the foot should go (inverse), and see the frames, the matrices with live numbers, the DH table and the servo angles, then send the leg to the real robot. It uses the closest-point inverse kinematics θ2 = atan2(z, r − L1) and explains why a 2-joint leg cannot reach every point.

---

### 1. Body-to-Hip Transformation (Translation + Rotation)

We define a **Body Frame $\{B\}$** at the geometric center of the robot's torso:
* $+X_B$ points **Forward** (nose)
* $+Y_B$ points **Left**
* $+Z_B$ points **Up**

Each of the 4 leg hips (`FR`, `FL`, `RR`, `RL`) is located at a translation vector $\mathbf{p}_{B \to H_i} = [\pm \frac{L}{2}, \pm \frac{W}{2}, 0]^T$ from the center of the body (where $L$ is body length and $W$ is body width), rotated by a mount angle $\psi_i$:

$$T_{B}^{H_i} = \begin{bmatrix} \cos\psi_i & -\sin\psi_i & 0 & x_{H_i} \\ \sin\psi_i & \cos\psi_i & 0 & y_{H_i} \\ 0 & 0 & 1 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix}$$

---

### 2. Denavit-Hartenberg (DH) Parameter Table (Single 2-DOF Leg)

Each of Sesame's 4 legs is a **2-Link Serial Manipulator** (Coxa + Tibia/Foot) with two revolute joints ($\theta_1, \theta_2$):
* **Joint 1 ($\theta_1$ — Hip Yaw Servo `R1, L1, R2, L2`):** Rotates horizontally around the vertical $Z_0$ axis to swing the leg forward and backward.
* **Joint 2 ($\theta_2$ — Foot Pitch Servo `R3, L3, R4, L4`):** Rotates vertically around the horizontal $Z_1$ axis (twisted by $\alpha_1 = +90^\circ$ relative to $Z_0$) to lift or plant the foot.

The standard **Denavit-Hartenberg (DH) Table** for one leg is:

| Link $i$ | Joint Name | $\theta_i$ (Joint Angle) | $d_i$ (Link Offset) | $a_i$ (Link Length) | $\alpha_i$ (Link Twist) | Physical Meaning |
| :---: | :--- | :---: | :---: | :---: | :---: | :--- |
| **1** | **Hip (Coxa)** | $\theta_1^*$ | $0$ | $L_1$ | $+90^\circ\ (\frac{\pi}{2})$ | Swings leg forward/back; twists axis $90^\circ$ from vertical to horizontal. |
| **2** | **Foot (Tibia)** | $\theta_2^*$ | $0$ | $L_2$ | $0^\circ$ | Lifts foot up/down to control reach and ground clearance $z$. |

Using the standard DH Homogeneous Transformation Matrix for each link:

$$T_{i-1}^{i} = \begin{bmatrix} \cos\theta_i & -\sin\theta_i\cos\alpha_i & \sin\theta_i\sin\alpha_i & a_i\cos\theta_i \\ \sin\theta_i & \cos\theta_i\cos\alpha_i & -\cos\theta_i\sin\alpha_i & a_i\sin\theta_i \\ 0 & \sin\alpha_i & \cos\alpha_i & d_i \\ 0 & 0 & 0 & 1 \end{bmatrix}$$

Multiplying $T_0^2 = T_0^1(\theta_1) \cdot T_1^2(\theta_2)$ gives the **Forward Kinematics (FK)** of the foot tip $(x, y, z)$ in the Hip Frame:

$$\begin{aligned}
x(\theta_1, \theta_2) &= (L_1 + L_2 \cos\theta_2)\cos\theta_1 \\
y(\theta_1, \theta_2) &= (L_1 + L_2 \cos\theta_2)\sin\theta_1 \\
z(\theta_1, \theta_2) &= L_2 \sin\theta_2
\end{aligned}$$

And solving backwards for $(\theta_1, \theta_2)$ gives the **Inverse Kinematics (IK)**:
1. **Hip Yaw Angle:** $\theta_1 = \text{atan2}(y, x)$ &rarr; controls **horizontal stride $(x, y)$**.
2. **Foot Lift Angle:** $\theta_2 = \arcsin\left(\frac{z}{L_2}\right)$ &rarr; controls **vertical foot height $z$**.

---

### 3. Translating Kinematics into Gaits via Sinusoidal CPG

To make the robot walk smoothly at $50\text{ Hz}$ ($\Delta t = 20\text{ ms}$), we drive $\theta_1(t)$ and $\theta_2(t)$ using a **Central Pattern Generator (CPG)** in [`include/movements/dynamic-gaits.h`](include/movements/dynamic-gaits.h) (`applyCpgFrame()`):

$$\begin{aligned}
\theta_{\text{hip}, i}(t) &= \theta_{\text{center}, i} + s_{\text{fwd}, i} \cdot d_i \cdot A_{\text{hip}} \sin(\Phi(t) + \phi_i) \\
\theta_{\text{foot}, i}(t) &= \theta_{\text{ground}, i} + s_{\text{lift}, i} \cdot A_{\text{lift}} \max\big(0,\ \cos(\Phi(t) + \phi_i)\big)
\end{aligned}$$

Why do we use $\sin()$ for the Hip and $\max(0, \cos())$ for the Foot?
* **Swing Phase ($\cos > 0$):** As $\sin(\phi)$ moves from $-1$ (back) to $+1$ (front), $\cos(\phi)$ is positive, lifting the foot smoothly into an arch through the air.
* **Stance Phase ($\cos \le 0$):** As $\sin(\phi)$ moves from $+1$ (front) to $-1$ (back), $\max(0, \cos(\phi)) = 0$, clamping the foot firmly on the floor so the hip pushes the robot's body forward!

---

#### Example Gait 1: Lion Acceleration Hunt Sprint (`runLionSprintGait`) — Pure Translation ($+v_x$)
1. **Coiling Phase:** Both front feet (`R3, L3`) flex by $45^\circ$ to lower the chest while all 4 hips rotate backward to load the legs like springs.
2. **Accelerating Rotary Gallop:** All 4 legs set thrust direction $d_i = +1$ (forward) with feline rotary phase offsets:
   $$\phi = \big[\phi_{\text{FR}} = 0,\ \phi_{\text{FL}} = 0.3\pi,\ \phi_{\text{RR}} = 1.3\pi,\ \phi_{\text{RL}} = \pi\big]$$
3. Across the sprint, oscillator frequency ramps continuously from $f = 1.2\text{ Hz} \to 3.4\text{ Hz}$ and stride amplitude widens from $26^\circ \to 42^\circ$, physically accelerating Sesame across the floor.

---

#### Example Gait 2: Zero-Radius Center Spin (`runSpinLeft` / `runSpinRight`) — Pure Rotation ($\pm\omega_z$)
To rotate around the robot's exact geometric center $(0,0)$ with zero translational drift ($v_x = 0, v_y = 0$), each foot must apply a **tangential velocity vector** $\mathbf{v}_i = \boldsymbol{\omega} \times \mathbf{r}_i$:
* For **Counter-Clockwise Spin (`spin_left`, $+\omega_z$):**
  * The **Right side legs (`FR`, `RR`)** drive **Forward** ($d_{\text{FR}} = +1, d_{\text{RR}} = +1$).
  * The **Left side legs (`FL`, `RL`)** drive **Backward** ($d_{\text{FL}} = -1, d_{\text{RL}} = -1$).
* Paired diagonally ($\phi = [0, \pi, \pi, 0]$), whenever `FR` pushes backward on the right side, `RL` pushes forward on the left side—creating a pure torque couple $\tau_z$ that spins Sesame cleanly in place around its center!

---

## 📍 "Come Here" (Wi-Fi Signal Homing)

Open the phone page → **🕹️ Steer** → **📍 Come Here**. Coconut measures how strongly its Wi-Fi access point hears your phone, then:
1. **Scans:** stands still, turns in 8 steps of 45°, averages the signal 1.2 s at each heading (face: thinking).
2. **Walks** toward the strongest heading for 5 s, then scans again.
3. **Stops** when the signal reaches the *arrive* target (slider on the card, default −45 dBm) and shows a happy face.

Keep the page open while it runs (the page's polling keeps the phone's signal reading fresh). The serial monitor prints a `[Scan] … contrast X dB` line after every scan; a contrast under 3 dB means the robot cannot tell direction in that spot — a 5×5 cm piece of aluminium foil behind the antenna (toward the tail) usually fixes it. The optional handheld controller (`[env:controller]`) does the same with a physical button and its own OLED.

## 🎮 Coconut Remote (Atech 14-Port ESP32-S3 board)

```bash
pio run -e controller_atech -t upload
```

| Module | Port | GPIO |
| :--- | :--- | :--- |
| Left LED grid | 1 | 9 (RGB) / 8 (RGBW) |
| Left button | 2 | switch 5, light 4 |
| Display 160×80 (double-width) | 3 + 4 | DC 16, CS 15, MOSI 17, SCLK 18 |
| Right button | 5 | switch 11, light 10 |
| Right LED grid | 6 | 13 (RGB) / 12 (RGBW) |
| Orientation sensor | 11 | SDA 43, SCL 44 |

It joins the robot's Wi-Fi by itself. The display shows the robot's emotion; the LED grids are its eyes. **Press both buttons together to switch mode** (left button light shows the mode colour):

| Mode | Controls |
| :--- | :--- |
| **PET** (cyan) | Left tap = wave left leg · right tap = wave right leg · left double = party · right double = come here · left triple = beat dance · right triple = rhythm echo · left hold = STOP · right hold = alive mode · shake = wiggle · lay face-down = robot lies down |
| **DRIVE** (green) | Hold a button = walk forward. While holding, tilt left / right to turn, tilt back to reverse. Release = stop. The screen shows the tilt numbers and the action being sent. |
| **PUPPET** (pink) | Hold a button and tilt: the robot's body leans the same way. |

In DRIVE and PUPPET a quick tap still waves (left tap = left leg, right tap = right leg); holding longer than 0.25 s drives or leans.

If tilting forward drives the wrong way, flip `ATECH_TILT_PITCH_SIGN` / `ATECH_TILT_ROLL_SIGN` (or `ATECH_TILT_SWAP_AXES`) in `config.h` section 10. If the picture is upside down, change `ATECH_TFT_ROTATION` between 1 and 3.

## 🧠 Brain Tab: Voice From the Phone, Taught Words & Crazy Modes

### 🗣️ Talk to Coconut with the phone's microphone
Works on the robot's own Wi-Fi with no internet and no robot mic. Open **🧠 Brain**, tap the text box, tap the **🎤 key on the phone keyboard** and speak (*"hey coconut"*, *"walk"*, *"backpack"*, *"come here"*, *"dance to the music"*, *"stop"*…). Typing works too. Why the keyboard: browsers block direct microphone access on a non-HTTPS page such as `http://192.168.4.1`, but keyboard dictation is allowed everywhere. The phrase → command table is [`include/voice/phrases.h`](include/voice/phrases.h); add your own lines. "walk / left / right / back" stop by themselves after 5 s.

### 🎓 Teach words to the robot's own microphone
The robot learns **your voice** by example (MFCC + Dynamic Time Warping, fully on the ESP32-S3, saved in flash):
1. Brain tab → **🎓 Teach Words**. Each row is a word and the command it runs (defaults: hey coconut → party, walk → forward, backpack → pack, stop → stop, come here → come, dance → dance).
2. Tap **🎓 0/3**, wait for the thinking face, say the word once from about half a metre. Repeat until it shows **3/3**.
3. Now say the word while the robot stands still. The box under the list shows what it heard and the **match distance**; use the **Match limit** slider if correct words are rejected (raise) or wrong sounds trigger (lower).

It is speaker-dependent, needs a reasonably quiet moment, and cannot hear while the servos move (so use the phone for "stop" while it walks).

### 🤪 Crazy modes
| Mode | Command | What happens |
| :--- | :--- | :--- |
| 🎵 **Beat Dance** | `beat` | Listens 4 s to music near it, finds the tempo, dances 16 beats on the beat, listens again. |
| 👏 **Rhythm Echo** | `echo` | Clap a rhythm, stay quiet a second, it stomps the rhythm back. |
| 🐶 **Alive Mode** | toggle / "be alive" | Pet behaviour: reacts to being picked up, spun, loud sounds; random antics; falls asleep when alone. |

## 🎤 Sound Commands (INMP441 microphone on the robot)

> **Off by default.** In a noisy room background sound can count as claps. Switch on with the 🎤 card's button or serial `mic on`.


Coconut does not understand words yet. It counts **loud bursts** (claps, or syllables shouted with a short pause between them) while standing still, then runs the matching command from `config.h` section 8:

| Say / do | Bursts | Command |
| :--- | :---: | :--- |
| one clap | 1 | surprised face only |
| **"BACK — PACK"** or 2 claps | 2 | `pack` (fold legs up) |
| **"WALK — WALK — WALK"** or 3 claps | 3 | `forward` (auto-stops after 6 s) |
| **"HEY — CO — CO — NUT"** or 4 claps | 4 | `party` 🥥 |
| 5 claps | 5 | `sprinkler` |

The **🎤 Sound Commands** card on the Steer tab shows the live level, the burst threshold (yellow mark) and the last command, so you can see whether your claps are being counted. The mic is ignored while the servos move and for 0.7 s afterwards. Serial: `mic`, `mic on`, `mic off`. Real word recognition ("Hey Coconut" as a wake word) needs either a newer Arduino core with Espressif's ESP-SR library or the Gemini bridge below.

## 🎙️ Voice Control (Gemini Live API & 3D Simulator)

You can control Sesame with your voice in **two ways**:

### 1. Instant Browser Voice Control in `tools/simulator.html` (Zero Setup)
1. Open [`tools/simulator.html`](tools/simulator.html) in Chrome or Edge.
2. Click **`🎙️ Voice Control: OFF`** in the top bar to switch it to **`🎙️ Voice: LISTENING...`**.
3. Say *"Lion"*, *"Spin left"*, *"Vortex"*, *"Smooth trot"*, *"Moonwalk"*, *"Dance"*, *"Wave"*, *"Play dead"*, or *"Stop"* and watch the 3D robot respond immediately!

### 2. Full Conversational AI with Gemini Live API (`extras/gemini_voice/voice_control.py`)
This add-on is parked in [`extras/`](extras/README.md) (it needs a Gemini API key). [`voice_control.py`](extras/gemini_voice/voice_control.py) uses the official `google-genai` SDK and **`gemini-3.8-live`** with **non-blocking Function Calling (`behavior="NON_BLOCKING"`)**:
* Streams your microphone audio (`16kHz` PCM) to Gemini Live and plays back Sesame's spoken voice (`24kHz` PCM).
* Automatically calls `control_sesame_robot(command, face)` whenever you ask Sesame to move, do a trick, or react.
* **Automatic OLED Lip-Sync:** Switches Sesame's OLED eyes to `talk_<mood>` (`talk_happy`, `talk_excited`, `talk_angry`, etc.) while Gemini is speaking and returns to `<mood>` when finished!

```bash
# 1. Install dependencies (on macOS, install portaudio first: brew install portaudio)
cd extras/gemini_voice
pip install -r requirements.txt

# 2. Set your Gemini API key
export GEMINI_API_KEY="your-gemini-api-key"

# 3. Run over Wi-Fi (default AP IP 192.168.4.1, or pass your home Wi-Fi IP / sesame-robot.local)
python3 voice_control.py --ip 192.168.4.1

# Or run over USB Serial cable:
python3 voice_control.py --serial /dev/cu.usbserial-0001

# Or test voice + tool calls without hardware connected:
python3 voice_control.py --dry-run
```

---

## 🔌 API & Integration

Sesame exposes a REST API so you can control it programmatically from Python, Node.js, or curl.

### 1. POST Command (`/api/command`)
Send poses, movements, or change facial expressions:

```bash
# Trigger a pose or gait
curl -X POST http://192.168.4.1/api/command \
     -H "Content-Type: application/json" \
     -d '{"command": "trot"}'

# Change OLED facial expression without moving
curl -X POST http://192.168.4.1/api/command \
     -H "Content-Type: application/json" \
     -d '{"face": "happy"}'

# Trigger movement and emotion together
curl -X POST http://192.168.4.1/api/command \
     -H "Content-Type: application/json" \
     -d '{"command": "wave", "face": "talk_happy"}'
```

### 2. GET Status (`/api/status`)
```bash
curl http://192.168.4.1/api/status
```
Returns:
```json
{
  "currentCommand": "",
  "currentFace": "happy",
  "networkConnected": false,
  "apIP": "192.168.4.1"
}
```

### 2b. Homing & Microphone (`/api/homing`, `/api/mic`)
```bash
curl "http://192.168.4.1/api/homing?start=1"      # robot starts coming to the phone
curl "http://192.168.4.1/api/homing?stop=1"
curl "http://192.168.4.1/api/homing?arrive=-50"   # change the arrive target (dBm)
curl  http://192.168.4.1/api/mic                  # {"level":-41.2,"floor":-58.0,"bursts":0,"lastCommand":"party",...}
curl "http://192.168.4.1/api/mic?enable=0"        # switch sound commands off
curl "http://192.168.4.1/api/say?text=hey%20coconut"   # phrase -> command (what the phone voice box uses)
curl "http://192.168.4.1/api/voice?teach=0"       # next utterance becomes an example for word slot 0
curl "http://192.168.4.1/api/brain?alive=1"       # alive mode on
```

### 3. Serial CLI Commands (USB 115200 baud)
When connected over USB Serial Monitor:
* `rn wf` / `rn wb` &rarr; Walk Forward / Walk Backward
* `rn tl` / `rn tr` &rarr; Turn Left / Turn Right
* `rn ln` &rarr; **Lion Hunt Acceleration Sprint (50Hz CPG)**
* `rn cpg` &rarr; **Smooth 50Hz CPG Diagonal Trot**
* `rn spl` / `rn spr` &rarr; **Zero-Radius Center Spin Left / Right (50Hz CPG)**
* `rn vx` &rarr; **Accelerating Vortex Center Spin (50Hz CPG)**
* `rn trt` / `rn bd` / `rn pc` / `rn cr` &rarr; Trot / Bound / Pace / Terrain Crawl
* `rn sl` / `rn sr` &rarr; Omnidirectional Strafe Left / Right
* `rn bl` &rarr; 3D Gimbal Balance Roll
* `rn mw` / `rn pr` / `rn wg` / `rn tw` / `rn bc` &rarr; Moonwalk / Prowl / Wiggle / Twist / Hop
* `rn pty` / `rn ac` / `rn rp` / `rn tt` / `rn lp` / `rn zb` / `rn ss` / `rn spk` &rarr; Party / Army Crawl / Ripple / Tiptoe / Limp / Zombie / Salsa / Sprinkler
* `rn cm` &rarr; **Come Here** (Wi-Fi homing) &nbsp;·&nbsp; `stop` (or `s`) &rarr; stop the current command, also works mid-gait
* `say <text>` &rarr; run a spoken-style phrase, e.g. `say hey coconut` &nbsp;·&nbsp; `words` / `teach N` / `forget N` &rarr; taught words
* `rn bt` / `rn ec` &rarr; Beat Dance / Rhythm Echo &nbsp;·&nbsp; `alive on` / `alive off` &rarr; Alive Mode
* `i2c` / `pca` &rarr; Scan the I2C bus / check the PCA9685 servo driver
* `mic` / `mic on` / `mic off` &rarr; Microphone level & sound-command switch
* `pad` / `pad raw` / `pad debug` / `pad forget` &rarr; Stadia controller (Bluetooth) status / print raw reports / print every device heard / delete pairing
* `rn rs` / `rn st` &rarr; Rest / Stand
* `face <name>` (or `fc <name>`) &rarr; Change OLED face (e.g., `face happy`, `face sleepy`)
* `subtrim` &rarr; Print current software calibration values
* `subtrim <motor> <offset>` &rarr; Adjust servo trim (e.g., `subtrim 0 5`)

---

## 🚀 Building & Flashing

### Prerequisites
* [PlatformIO IDE](https://platformio.org/) (VS Code extension or CLI).

### Build & Upload
1. Clone this repository and open the folder in PlatformIO.
2. Connect your ESP32 via USB.
3. Build and upload:
   ```bash
   pio run -t upload
   ```
4. Open the serial monitor:
   ```bash
   pio device monitor -b 115200
   ```
5. Connect your phone to `Coconut_Controller` Wi-Fi (password: `AP_PASS` in `include/config.h`) and start exploring!

### Handheld controller (optional)
```bash
pio run -e controller -t upload     # Adafruit HUZZAH32 + OLED (SDA→GPIO23, SCL→GPIO22) + button (GPIO27→GND)
pio device monitor -e controller
```


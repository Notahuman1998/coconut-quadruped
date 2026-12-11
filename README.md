# 🥥 Coconut: a walking robot you can build

<p align="center"><img src="docs/media/coconut.gif" width="360" alt="Coconut spinning in place, seen from above"></p>

### 🎬 Watch it walk

https://github.com/user-attachments/assets/f6ead991-565d-49ca-a716-d470b20680d7

Coconut is a small **4-legged robot dog** with 8 servo motors, a face on a tiny OLED screen, and a control app on your phone. It runs on a **Seeed XIAO ESP32-S3** and is programmed in C++ with **PlatformIO**.

> **Credit:** Coconut is my build of the open-source [Sesame Robot](https://github.com/dorianborian/sesame-robot) by dorianborian, extended with emotion moves, Bluetooth gamepad control and property tests. Licensed under [Apache-2.0](LICENSE), like the original.

## ✨ What can it do?

- 🚶 **Walk, trot, spin and dance**: 30+ moves, from a careful crawl to a lion sprint
- 😊 **Show feelings**: animated eyes on the OLED, plus emotion moves (happy, sad, scared…)
- 📱 **Phone control**: the robot makes its own Wi-Fi, and a control app opens on your phone. No install.
- 🎤 **Listen**: clap commands, words you teach it, or a full AI conversation
- 🔌 **Talk to programs**: a simple web API for Python, ROS or AI projects

<details>
<summary>Full feature list</summary>

An expressive, 8-Degrees-of-Freedom (8-DOF) quadruped robot controller running on a **Seeed XIAO ESP32-S3** using the Arduino framework in **PlatformIO**. 

Sesame features animated OLED facial expressions, coordinated gaits and poses, an offline Captive Portal web dashboard (**"Warm Cozy Studio"**), REST APIs for Python / AI integration, and Bluetooth gamepad control.

* **8-DOF Quadruped Kinematics:** Coordinated multi-servo gaits (Creep Walk, Diagonal Trot, Moonwalk, Prowl Sneak, Puppy Hop, Wiggle, and Dance).
* **Animated OLED Face:** 128×64 I2C SSD1306 display acting as an emotional face with multi-frame expressions (Happy, Cute, Thinking, Angry, Sleepy, Surprised, etc.).
* **Warm Cozy Studio Web Dashboard:** Zero-install mobile web app served directly from ESP32 flash (`PROGMEM`) via a DNS Captive Portal.
* **REST & Serial API:** Full HTTP endpoints and USB Serial CLI for controlling locomotion and facial expressions from external Python scripts, ROS, or AI vision systems.
* **Gamepad & Touch Support:** Tactile mobile controller with haptic feedback, plus plug-and-play Bluetooth gamepad support (Xbox, PlayStation, etc.).
* **Subtrim Joint Calibration:** Individual software servo angle offsets to calibrate physical horn alignments without taking the robot apart.
* **Low-Power / Cool Operation:** Dynamic Wi-Fi TX power throttling and non-blocking RTOS idling to keep the ESP32 cool and power-efficient.
* **📍 "Come Here" Wi-Fi Homing:** Press a button on the phone page (or the handheld controller) and Coconut spin-scans the Wi-Fi signal strength to find you and walks over.
* **🎤 Sound Commands:** An INMP441 microphone counts claps / shouted syllables while the robot stands still: `BACK-PACK` → backpack fold, `WALK-WALK-WALK` → walk, `HEY-CO-CO-NUT` → Coconut Party.

</details>

## 🚀 Where to start

New to robots? **You don't need to read everything.** Pick one row:

| I want to… | Go here |
| :--- | :--- |
| 🔧 **Build my own Coconut** | [START_HERE.md](START_HERE.md): 9 short steps, from a box of parts to a robot that stands and waves |
| 🖥️ **Try it without a robot** | [3D simulator](https://notahuman1998.github.io/coconut-quadruped/tools/simulator.html): opens in your browser, on a phone or a laptop ([source](tools/simulator.html)) |
| 🧭 **Understand the code** | [CODE_MAP.md](CODE_MAP.md): what every folder does, and "I want to change… → this file" |
| 🎓 **Test what I learned** | [Coconut quiz](https://notahuman1998.github.io/coconut-quadruped/learn/coconut-quiz.html): opens in your browser, on a phone or a laptop ([source](learn/coconut-quiz.html)) |

## 📚 Learn more

Each topic in a few sentences. Click **Read more** when you're curious.

### ⚡ Electronics
The brain is a tiny XIAO ESP32-S3 board. Eight servo motors move the legs, driven by a PCA9685 board, and an OLED screen shows the face. **The one rule:** the servos get their own power supply, never the brain's.
**[Read more →](docs/electronics.md)** boards, pin map, wiring, power

### 💻 Firmware
The robot's program is C++, built and uploaded with one PlatformIO command. Every setting (pins, Wi-Fi name, servo limits) lives in one file: `include/config.h`. You can type commands to the robot through the serial monitor.
**[Read more →](docs/firmware.md)** code structure, build & flash, serial commands

### 📐 Robotics math
Each leg has 2 joints: one swings it forward and back, one lifts the foot. Kinematics is the math that turns "put the foot here" into servo angles. The robot's own **Kinematics** page lets you drag a foot and watch the numbers change.
**[Read more →](docs/robotics-math.md)** frames, DH table, forward & inverse kinematics, CPG

### 🏃 Gaits & moves
A gait is a pattern of leg movements, like a trot or a crawl. The smooth gaits come from sine waves updated 50 times per second, so each leg moves in a gentle loop: lift, swing, plant, push.
**[Read more →](docs/gaits.md)** every move, its command and its code

### 📱 Web studio & API
Connect your phone to the robot's Wi-Fi and the **Warm Cozy Studio** app opens: steer, pick poses, change faces, calibrate the legs. Programs can send the same commands with simple web requests.
**[Read more →](docs/web-and-api.md)** app tabs, REST API with examples

### 🎤 Voice & AI
Speak through your phone keyboard's mic, teach the robot words with its own microphone, or clap a command. With a Gemini API key, it can hold a real conversation and move while it talks.
**[Read more →](docs/voice-and-ai.md)** brain tab, taught words, sound commands, Gemini Live

### 🎮 Controllers
Besides the phone: a Bluetooth gamepad, the **Coconut Remote** (a board you tilt to steer), and a **Come Here** mode where the robot finds you by your phone's Wi-Fi signal.
**[Read more →](docs/controllers.md)** Come Here, Coconut Remote, gamepad

## 📖 More

- [debug/README.md](debug/README.md): every problem we hit while building, and how we fixed it
- [CHANGELOG.md](CHANGELOG.md): what changed, and when
- [extras/](extras/README.md): parked add-ons (glasses, Gemini voice…)

## 📄 License & credit

Apache-2.0, see [LICENSE](LICENSE). Built on the open-source [Sesame Robot](https://github.com/dorianborian/sesame-robot) by dorianborian.

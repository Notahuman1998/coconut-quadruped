# 🥥 Coconut: a walking robot you can build

<p align="center"><img src="docs/media/coconut.gif" width="360" alt="Coconut spinning in place, seen from above"></p>

### Watch it walk

https://github.com/user-attachments/assets/f6ead991-565d-49ca-a716-d470b20680d7

Coconut is a small **4-legged robot dog** with 8 servo motors, a face on a tiny OLED screen, and a control app on your phone. It runs on a **Seeed XIAO ESP32-S3** and is programmed in C++ with **PlatformIO**.

> **Credit:** The original robot is the [Sesame Robot](https://github.com/dorianborian/sesame-robot), designed by Dorian ([dorianborian](https://github.com/dorianborian)). Coconut is my build of it, with a body from [Oreo](https://github.com/grim0000/oreo) by Sunil J. I added emotion moves, Bluetooth gamepad control and property tests. Licensed under [Apache-2.0](LICENSE), like the original.

## What can it do?

- **Walk, trot, spin and dance**: 30+ moves, from a careful crawl to a lion sprint
- **Show feelings**: animated eyes on the OLED, plus emotion moves (happy, sad, scared…)
- **Phone control**: the robot makes its own Wi-Fi, and a control app opens on your phone. No install.
- **Listen**: clap commands, words you teach it, or a full AI conversation
- **Talk to programs**: a simple web API for Python, ROS or AI projects

<details>
<summary>Full feature list</summary>

The robot has 8 degrees of freedom (8-DOF) and runs on a Seeed XIAO ESP32-S3 with the Arduino framework in PlatformIO. Older notes call it Sesame, after the robot it is based on.

* **Gaits:** creep walk, diagonal trot, moonwalk, prowl sneak, puppy hop, wiggle and dance.
* **Face:** a 128×64 I2C SSD1306 OLED with animated expressions (happy, cute, thinking, angry, sleepy, surprised and more).
* **Warm Cozy Studio:** the phone app. The robot serves it from its own flash (`PROGMEM`) through a DNS captive portal, so it works offline and there is nothing to install.
* **REST and serial API:** HTTP endpoints and a USB serial command line, so Python scripts, ROS or AI vision programs can move the robot and change its face.
* **Gamepad and touch:** on-screen controls with vibration, and Bluetooth gamepads (Xbox, PlayStation and others).
* **Leg calibration:** a small angle offset for each servo, so you can correct a crooked horn without taking the robot apart.
* **Low power:** the Wi-Fi power is turned down when it can be, and the idle code doesn't block, which keeps the ESP32 cool.
* **"Come Here":** press a button on the phone page or the handheld controller. Coconut spins to measure the Wi-Fi signal, works out where you are and walks over.
* **Sound commands:** an INMP441 microphone counts claps or shouted syllables while the robot stands still. `BACK-PACK` does the backpack fold, `WALK-WALK-WALK` walks, and `HEY-CO-CO-NUT` starts the Coconut Party.

</details>

## Where to start

New to robots? **You don't need to read everything.** Pick one row:

| I want to… | Go here |
| :--- | :--- |
| **Build my own Coconut** | [START_HERE.md](START_HERE.md): 9 short steps, from a box of parts to a robot that stands and waves |
| **Try it without a robot** | [3D simulator](https://notahuman1998.github.io/coconut-quadruped/tools/simulator.html): opens in your browser, on a phone or a laptop ([source](tools/simulator.html)) |
| **Understand the code** | [CODE_MAP.md](CODE_MAP.md): what every folder does, and "I want to change… → this file" |
| **Test what I learned** | [Coconut quiz](https://notahuman1998.github.io/coconut-quadruped/learn/coconut-quiz.html): opens in your browser, on a phone or a laptop ([source](learn/coconut-quiz.html)) |

## Learn more

Each topic in a few sentences. Click **Read more** when you're curious.

### Electronics
The brain is a tiny XIAO ESP32-S3 board. Eight servo motors move the legs, driven by a PCA9685 board, and an OLED screen shows the face. The servos must have their own power supply, never the brain's.
**[Read more →](docs/electronics.md)** boards, pin map, wiring, power

### Firmware
The robot's program is C++, built and uploaded with one PlatformIO command. Every setting (pins, Wi-Fi name, servo limits) lives in one file: `include/config.h`. You can type commands to the robot through the serial monitor.
**[Read more →](docs/firmware.md)** code structure, build & flash, serial commands

### Robotics math
Each leg has 2 joints: one swings it forward and back, one lifts the foot. Kinematics is the math that turns "put the foot here" into servo angles. The robot's own **Kinematics** page lets you drag a foot and watch the numbers change.
**[Read more →](docs/robotics-math.md)** frames, DH table, forward & inverse kinematics, CPG

### Gaits and moves
A gait is a pattern of leg movements, like a trot or a crawl. The smooth gaits come from sine waves updated 50 times per second, so each leg moves in a gentle loop: lift, swing, plant, push.
**[Read more →](docs/gaits.md)** every move, its command and its code

### Web studio and API
Connect your phone to the robot's Wi-Fi and the **Warm Cozy Studio** app opens: steer, pick poses, change faces, calibrate the legs. Programs can send the same commands with simple web requests.
**[Read more →](docs/web-and-api.md)** app tabs, REST API with examples

### Voice and AI
Speak through your phone keyboard's mic, teach the robot words with its own microphone, or clap a command. With a Gemini API key, it can hold a real conversation and move while it talks.
**[Read more →](docs/voice-and-ai.md)** brain tab, taught words, sound commands, Gemini Live

### Controllers
Besides the phone: a Bluetooth gamepad, the **Coconut Remote** (a board you tilt to steer), and a **Come Here** mode where the robot finds you by your phone's Wi-Fi signal.
**[Read more →](docs/controllers.md)** Come Here, Coconut Remote, gamepad

## More

- [debug/README.md](debug/README.md): every problem we hit while building, and how we fixed it
- [CHANGELOG.md](CHANGELOG.md): what changed, and when
- [extras/](extras/README.md): parked add-ons (glasses, Gemini voice…)

## License and credit

Apache-2.0, see [LICENSE](LICENSE). Built on the open-source [Sesame Robot](https://github.com/dorianborian/sesame-robot) by Dorian (dorianborian), with a body from [Oreo](https://github.com/grim0000/oreo) by Sunil J.

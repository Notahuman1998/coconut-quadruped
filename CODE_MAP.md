# 🗺️ Coconut Code Map

**Read this first when you come back to the code after a long time.** It takes about 10 minutes and tells you how the robot's program is put together, what every folder is for, and where to change things. It is short on purpose. The details live in the code comments.

> New to the robot itself (parts, wiring, first upload)? Start with [START_HERE.md](START_HERE.md) instead.

---

## 0. How this project stays understandable

Big robot projects (ROS robots, robot dogs, drones) are far too big for one person to remember. They stay readable with a few habits. We copy the six that matter for a project this size:

| Habit in big robot projects | How Coconut does it |
|---|---|
| **Settings are separate from code** (ROS uses parameter files) | Every number you may want to tune is in **`include/config.h`**, with a table of contents at the top. |
| **One job per module** (ROS "packages": drivers, control, planning) | One folder per job: `movements/`, `sensors/`, `gamepad/`, `studio/` … (section 4). |
| **Clear messages between modules** (ROS topics) | Everything talks through **one command string**, `currentCommand` (section 2). |
| **A map of the architecture** | This file. |
| **Naming patterns** (style guides) | `init…()` once, `update…()` every loop, `run…Pose()` a move (section 5). |
| **Tests and a record of *why*** | `tools/servo_stress/` and `tools/property_tests/` test moves and safety rules on the laptop; `CHANGELOG.md` says what changed and why; `debug/README.md` keeps old bug stories. |

**Two rules that keep this map true:**
1. When you add or rename something, update the table in section 6.
2. Run the checker. It fails if this file mentions a file or name that no longer exists:
   ```bash
   python3 tools/check_code_map.py
   ```

---

## 1. The robot in one picture

```
   INPUTS (who asks for a move)                       THE ONE MESSAGE           OUTPUT
 ┌──────────────────────────────────────────┐
 │ Web app button   (HTTP /cmd?pose=wave)   │──┐
 │ Studio page      (HTTP /api/studio/...)  │──┤
 │ Atech controller (UDP "DRIVE cpg_trot")  │──┤     currentCommand = "wave"
 │ Stadia controller (Bluetooth reports)    │──┼──▶  (a text variable)  ──▶ executeActiveCommand()
 │ Voice / claps / taught words             │──┤                              │ runs the matching move:
 │ Serial monitor ("rn wv")                 │──┤                              ▼ runWavePose(), runCpgTrotGait()…
 │ Alive mode, fall recovery (automatic)    │──┘                        setServoAngle() / smoothMoveServosTo()
 └──────────────────────────────────────────┘                                 │
                                                                   PCA9685 board (I2C) ──▶ 8 servos
```

**The key idea:** inputs never move servos themselves. They only set `currentCommand`. One place, `executeActiveCommand()` in `include/command-processor.h`, turns that name into a move. So you can add a new input or a new move without touching the other side.

**A move can be stopped halfway** because long moves keep calling `pressingCheck()` or `delayWithFace()` (in `include/network-manager.h`). Those small waits also check the web server, the Atech controller (`updateHoming()`) and the Stadia (`updateStadiaPad()`). If `currentCommand` changes, the move notices on its next check, stands up and returns.

---

## 2. What happens when

### At power-on: `setup()` in `src/main.cpp`
| Order | Function | What it does |
|---|---|---|
| 1 | `initServos()` | Starts the PCA9685 servo board (servos stay off). |
| 2 | `initStressTestRecorder()` + boot log | Works out **why the robot (re)started** and prints it (`Brownout` = the power dipped). |
| 3 | `initRecorder()`, `initDisplay()` | Saved macro, OLED face. |
| 4 | `initMoveStudio()` | Loads custom moves and the controller button map from flash. |
| 5 | `initNetwork()` | Wi-Fi `Coconut_Controller`, web pages, all web addresses. |
| 6 | `initStadiaPad()` | Starts the Bluetooth task that looks for the Stadia. |
| 7 | `startupStandUp()` | Servos on one by one, then a **slow** glide to standing (`STARTUP_STAND_MS`). |
| 8 | `initImu()` | Takes "level" from the standing pose, so it must come after 7. |
| 9 | `initMic()`, `initWordRecognizer()` | Microphone task, taught words. |

### Forever after: `loop()` in `src/main.cpp`
`updateNetwork()` → face animation → `updateImuReactions()` → `updateFallRecovery()` → `updateStadiaPad()` → **`executeActiveCommand()`** → `handleSerialCli()` → voice and sound → `updateAliveMode()` → `checkTimedCommand()` → `checkPowerSavingAndDeepSleep()` (relax after 30 s idle, deep sleep after 15 min).

### Running at the same time (background tasks)
| Task | File | Job | Talks to the main loop through |
|---|---|---|---|
| Main loop | `src/main.cpp` | Everything above | — |
| Microphone task | `include/sensors/mic-inmp441.h` | Reads the mic all the time, measures loudness, counts claps | `micLevelDb`, `micBurstCount` |
| Stadia task | `include/gamepad/stadia-ble.h` | Scans, connects, pairs; copies each button report into a buffer | `stadiaRaw` (copied inside a critical section) |
| Wi-Fi / Bluetooth stacks | ESP32 system | Radio work | — |

**Rule for tasks:** a background task only *stores* data. The main loop *acts* on it. Shared data is copied while protected (`portENTER_CRITICAL`), so the two never read half-written data.

---

## 3. How a message reaches the robot

| From | Message | Read by |
|---|---|---|
| Web app | `GET /cmd?pose=wave` | `handleCommandWeb()` in `include/network-manager.h` |
| Studio page | `POST /api/studio/save`, `/play`, `/pose`, `/padmap` | `include/studio/studio-api.h` (every request passes the guards in `include/studio/move-studio.h`) |
| Atech controller | UDP port 4210: `CTRL <seq> wave_left`, `DRIVE cpg_trot 120`, `LEAN 10 -5` | `updateHoming()` in `include/homing.h` |
| Stadia controller | Bluetooth LE HID report, 9 bytes | `updateStadiaPad()` in `include/gamepad/stadia-ble.h` |
| Voice, claps, taught words | text or burst count | `runVoiceCommand()` in `include/voice/voice-control.h` |
| Serial monitor | `rn wv`, `pad`, `mic test` … | `handleSerialCli()` in `include/command-processor.h` |

---

## 4. Folder map

### Robot firmware (what runs on the robot's XIAO ESP32-S3)
```
src/main.cpp                  setup(), loop(), power saving, slow power-on stand-up
include/
  config.h                    ★ EVERY SETTING (pins, Wi-Fi, servo limits, stand pose, timings, guards)
  servo-controller.h          talks to the PCA9685: setServoAngle(), relax, gentle wake-up
  command-processor.h         currentCommand -> move (executeActiveCommand) + serial commands
  network-manager.h           Wi-Fi, web server, web addresses, delayWithFace()/pressingCheck()
  captive-portal.h            the main web app (one big HTML page)
  timed-command.h             startCommand(): run a command with an automatic stop
  homing.h                    "come here" + messages from the Atech controller
  recorder.h                  record / replay a list of commands (main web app)
  movements/                  ALL MOVES
    movement-common.h           servo names (R1..L4), smoothMoveServosTo(), list of all moves
    static-poses.h              moves in place: stand, rest, wave, dance, bow…
    emotions.h                  emotion moves (happy, sad, angry, scared, love…) built from keyframe tables
    dynamic-gaits.h             walking: step-by-step gaits and smooth 50 Hz "CPG" gaits
  sensors/                    IMU (tilt, falls, balance modes), microphone, clap commands
  behaviors/                  alive mode, fall recovery, puppet, beat dance, rhythm echo
  voice/                      phrases, taught-word recogniser
  gamepad/stadia-ble.h        Stadia controller over Bluetooth
  studio/                     the /studio beginner page: guards + storage, web API, the page
  screen/                     OLED faces (robot) and controller displays
```

### Other programs and folders
| Path | What it is |
|---|---|
| `src/controller_atech/` | Firmware for the Atech controller board (`pio run -e controller_atech`) |
| `src/pad_lite/` | Second, simpler Atech pad for 2-player arcade games |
| `src/controller/` | Old HUZZAH32 "come here" controller |
| `lib/atech_drivers/` | Drivers for the Atech modules (display, buttons, LEDs, IMU, mic, speaker) |
| `arcade/` | Laptop browser game played with the Atech controller |
| `tools/servo_stress/` | **Crash counter:** replays every move on the laptop and scores servo abuse |
| `tools/property_tests/` | **Safety rules:** tests that try hundreds of random inputs against the real servo, move and Studio code (run `tools/property_tests/run.sh`; read its README first) |
| `tools/simulator.html` | 3D browser simulator of the robot |
| `learn/coconut-quiz.html` | Explainers, bug knowledge base, quiz, coding challenges |
| `debug/README.md` | Old bugs and how they were fixed |
| `extras/` | Parked add-ons not needed for Coconut (glasses, UNO Q, Gemini) |
| `CHANGELOG.md` | Every change, newest first, **with the reason** |

**Why almost everything is a `.h` file:** `src/main.cpp` includes the headers, and the headers include each other, so the compiler sees the robot firmware as **one big file**. That is why functions are written straight into headers, often marked `inline`. It keeps the build simple. The cost: **the order of `#include` lines matters.** A file can only use what was included before it, which is why `config.h` declares some functions early (bottom of the file).

---

## 5. Naming patterns (learn these and the code reads itself)

| Pattern | Meaning | Examples |
|---|---|---|
| `init…()` | Runs **once** in `setup()` | `initServos()`, `initStadiaPad()` |
| `update…()` | Runs **every loop**, must return quickly | `updateStadiaPad()`, `updateHoming()` |
| `run…Pose()` / `run…Gait()` | A **move**. Blocks until done or stopped, ends with `runStandPose()` | `runWavePose()`, `runCpgTrotGait()` |
| `handle…()` | Answers a **web request** (or the serial monitor) | `handleStudioSave()`, `handleSerialCli()` |
| `…_MS`, `…Ms` | A time in **milliseconds** | `STARTUP_STAND_MS`, `lastActivityMs` |
| `ALL_CAPS` | A setting or constant | `WAVE_TOP`, `STADIA_DEADZONE` |
| Prefix = module | `stadia…` Bluetooth pad, `studio…` beginner page, `mic…` microphone, `imu…` tilt sensor, `homing…` come-here, `rec…` recorder, `alive…`, `fall…` | `stadiaConnected`, `micLevelDb` |

**Servo channel order is always** `R1 R2 L1 L2 R4 R3 L3 L4` (channels 0–7):
- R/L = right/left; 1, 2 = hips (front, back); 3, 4 = feet (front, back).
- **Feet are mirrored:** R4 and L3 are down at **0°**, R3 and L4 are down at **180°**.

---

## 6. "I want to change…" (search the name with Cmd+Shift+F)

| I want to… | File | Search for |
|---|---|---|
| make the power-on stand-up faster or slower | `include/config.h` | `STARTUP_STAND_MS` |
| change the standing pose | `include/config.h` | `STAND_POSE` |
| change the Wi-Fi name or password | `include/config.h` | `AP_SSID` |
| change a pin | `include/config.h` | `I2C_SDA` |
| relax the servos later or sooner | `include/config.h` | `SERVO_IDLE_RELAX_MS` |
| change when it deep-sleeps | `include/config.h` | `DEEP_SLEEP_TIMEOUT_MS` |
| change the servo pulse range (careful!) | `include/config.h` | `SERVO_MIN_PULSE_US` |
| fix a leg standing a few degrees crooked | `include/config.h` (or serial `subtrim`) | `servoSubtrim` |
| change how far hips may swing | `include/config.h` | `servoMinAngle` |
| make the wave higher, lower or gentler | `include/config.h` | `WAVE_TOP` |
| change the Studio safety limits | `include/config.h` | `STUDIO_MIN_GLIDE_MS` |
| change the Stadia stick dead zone | `include/config.h` | `STADIA_DEADZONE` |
| change the default Stadia buttons | `include/studio/move-studio.h` (or the /studio page, no code) | `PAD_DEFAULT_CMDS` |
| change the walking speed range of the stick | `include/gamepad/stadia-ble.h` | `driveSpeedScale` |
| change how long driving continues after the controller goes quiet | `include/config.h` | `CONTROLLER_DRIVE_TIMEOUT_MS` |
| change clap sensitivity | `include/config.h` | `MIC_BURST_DB` |
| change fall detection | `include/config.h` | `FALL_TILT_DEG` |
| change how often alive mode does tricks | `include/config.h` | `ALIVE_ANTIC_MIN_MS` |
| change the "come here" arrive distance | `include/config.h` | `HOMING_ARRIVE_RSSI` |
| change the Atech controller's pins | `include/config.h` | `ATECH_GRID_L_PIN_A` |
| see what a command name does | `include/command-processor.h` | `executeActiveCommand` |
| add a new pose | `include/movements/static-poses.h` | `runBowPose` |
| add or tune an emotion move (a table of keyframes) | `include/movements/emotions.h` | `runSadPose` |
| add a new smooth gait | `include/movements/dynamic-gaits.h` | `applyCpgFramePerLeg` |
| add a serial command | `include/command-processor.h` | `handleSerialCli` |
| add a web address (API) | `include/studio/studio-api.h` | `registerStudioRoutes` |
| change the main web app | `include/captive-portal.h` | `index_html` |
| change the Studio page | `include/studio/studio-page.h` | `studio_html` |
| change what words or phrases do | `include/voice/phrases.h` | `VOICE_PHRASES` |
| add or change a face | `include/screen/face-bitmaps.h` | `FACE_LIST` |
| change how the servos wake up after relaxing | `include/servo-controller.h` | `wakeServosGently` |
| change the Bluetooth pairing / reconnect logic | `include/gamepad/stadia-ble.h` | `stadiaTask` |
| change the order things start at power-on | `src/main.cpp` | `startupStandUp` |
| test how hard a move is on the servos | `tools/servo_stress/stress.cpp` | `CMDS` |
| undo a change / go back to an older version | `START_HERE.md` | `git restore` |
| add a safety rule that is checked on every change | `tools/property_tests/props.cpp` | `PROPS` |

---

## 7. Recipes

### Add a new pose (example: `stretch`)
1. Write a function `runStretchPose` in `include/movements/static-poses.h`. **Glide** with `smoothMoveServosTo()`, and end with `runStandPose(1)`.
2. Add `void runStretchPose();` to the list in `include/movements/movement-common.h`.
3. Add `else if (cmd == "stretch") runStretchPose();` in `executeActiveCommand()` in `include/command-processor.h`.
4. Add it to the crash counter's `CMDS` list in `tools/servo_stress/stress.cpp`, run `tools/servo_stress/run.sh`, and check it has **0 ground hits**.
   If you allow it on controller buttons (step 5), also add it to the `SAFE` list in `tools/property_tests/props.cpp`: `tools/property_tests/run.sh` fails until you do.
5. Optional: a web button (`include/captive-portal.h`), a voice phrase (`include/voice/phrases.h`), or allow it on controller buttons (`STUDIO_COMMANDS` in `include/studio/move-studio.h`).

### Add an emotion (easier than a pose: no servo numbers)
1. In `include/movements/emotions.h`, copy a `run...Pose()` function. Its table has one line per keyframe: how far each leg's foot is lifted (`lift`), how far each hip swings (`swing`), the glide time and a pause. Leg order: front-right, rear-right, front-left, rear-left.
2. Do steps 2 and 3 of the recipe above (prototype in `include/movements/movement-common.h`, one line in `executeActiveCommand()`).
3. Add it to the `EMOTIONS` list in `tools/property_tests/props.cpp` and the `SAFE` list. `tools/property_tests/run.sh` then checks it is gentle, ends standing and stops when cancelled.
4. Optional: a button in the Poses tab (`include/captive-portal.h`), `STUDIO_COMMANDS`, a phrase in `include/voice/phrases.h`.

### Add a setting
Put it in the right section of `include/config.h` with a comment saying **what it does and its unit**. Use it by name. Never copy the number into another file.

### Rules that keep the servos alive (in code)
- Big moves **glide** (`smoothMoveServosTo()`), they never jump with `setServoAngle()`.
- A glide can't be faster than the servo: about 0.1 s per 60°.
- Never drive a foot into its 180° end-stop while it's in the air (`WAVE_TOP` is 165 for this reason).
- Check new moves with `tools/servo_stress/run.sh`.
- After changing moves, the servo code or the Studio, run `tools/property_tests/run.sh`. It checks these rules on hundreds of random cases.

---

## 8. Where to read more
| File | For |
|---|---|
| [START_HERE.md](START_HERE.md) | Building and first upload |
| [README.md](README.md) | The full manual: every move, serial command, web address |
| [CHANGELOG.md](CHANGELOG.md) | What changed and **why**, newest first |
| [debug/README.md](debug/README.md) | Old bugs and fixes |
| [learn/coconut-quiz.html](learn/coconut-quiz.html) | Explainers, bug knowledge base, quiz, challenges |
| `http://192.168.4.1/studio` | Make moves, map the controller, learn kinematics (📐 tab) |

# 🥥 Start Here: Build Your Own Coconut

Coconut is a small 4-legged robot with 8 servos, a face on a tiny screen, and a web app on your phone. This page takes you from a box of parts to a robot that stands up and waves. Go step by step and do not skip the checks: they find most problems before anything breaks.

**You do not need to read the rest of the project to get started.** When you want more, see [What to read next](#9-what-to-read-next).

---

## 1. What you need

### Parts
| Part | How many | Notes |
| --- | --- | --- |
| **Seeed XIAO ESP32-S3** | 1 | The robot's brain |
| **PCA9685** 16-channel servo board | 1 | Drives the 8 servos |
| **MG90S** servos (metal gears) | 8 + 2 spare | Cheaper SG90 (plastic gears) break much faster |
| **0.96" OLED, SSD1306, I2C** (128×64) | 1 | The face |
| **MPU6050** IMU | 1 | Tilt sensor: balance, fall detection. Optional, but recommended |
| **INMP441** microphone | 1 | Optional: sound commands |
| **5–6 V, 5 A buck converter (UBEC)** | 1 | Power for the servos |
| **Battery** | 1–2 | A small 3.7 V LiPo for the XIAO, and a battery for the servo converter (for example 2× 18650 Li-ion with protection) |
| 3D-printed body and legs | 1 set | From the original Sesame Robot design files |
| Wires, M2 screws, heat shrink | — | |

### On your computer
1. **VS Code** (free).
2. The **PlatformIO** extension in VS Code (search "PlatformIO IDE" in Extensions).
3. Open this project folder in VS Code (`File → Open Folder`).

---

## 2. Wiring

### The I2C bus: 3 devices share 2 wires
The servo board, the face and the IMU all connect to the **same two pins** on the XIAO:

| Wire | XIAO pad | Goes to |
| --- | --- | --- |
| SDA | **D4** | PCA9685 SDA, OLED SDA, MPU6050 SDA |
| SCL | **D5** | PCA9685 SCL, OLED SCL, MPU6050 SCL |
| 3.3 V | **3V3** | PCA9685 VCC, OLED VCC, MPU6050 VCC |
| GND | **GND** | GND of everything |

### Servos into the PCA9685
Plug each servo into its channel. The names say which leg: **R/L** = right/left, **1–2** = hips, **3–4** = feet.

| Channel | Servo | Where |
| --- | --- | --- |
| 0 | R1 | front-right hip |
| 1 | R2 | rear-right hip |
| 2 | L1 | front-left hip |
| 3 | L2 | rear-left hip |
| 4 | R4 | rear-right foot |
| 5 | R3 | front-right foot |
| 6 | L3 | front-left foot |
| 7 | L4 | rear-left foot |

Check the plug direction: the **brown/black** servo wire goes to **GND** on the board.

### Power (the most important part)
- **Servos:** battery → 5–6 V converter → PCA9685 **V+** screw terminal.
- **XIAO:** USB cable, or a 3.7 V LiPo on the BAT pads on its back.
- **Connect the GND of the servo power to the GND of the XIAO.** Without this, nothing works properly.
- ⚠️ **Never power the servos from the XIAO's 3V3 or 5V pin.** 8 servos need several amps; the XIAO resets or burns.

### Microphone (optional)
INMP441: SCK → **D0**, WS → **D1**, SD → **D3**, L/R → GND, VDD → **3V3** (never 5 V).

---

## 3. Upload the robot code

1. Plug the **robot's XIAO** into the computer with USB. (If you also have a controller board, unplug it, so you cannot flash the wrong one.)
2. Open the PlatformIO terminal in VS Code and find the port:
   ```bash
   pio device list
   ```
   It looks like `/dev/cu.usbmodem1101` (Mac) or `COM5` (Windows).
3. Upload:
   ```bash
   pio run -e esp32dev -t upload --upload-port /dev/cu.usbmodem1101
   ```
4. Open the serial monitor (the robot's text messages):
   ```bash
   pio device monitor -b 115200
   ```

> If `pio` is "not found" in a normal terminal, use the PlatformIO terminal in VS Code, or `~/.platformio/penv/bin/pio` on a Mac.

---

## 4. First checks (before the legs go on!)

Type these in the serial monitor and press Enter:

| Type | You should see |
| --- | --- |
| `i2c` | Devices at **0x40** (servo board), **0x3C** (face), **0x68** (IMU) |
| `pca` | The servo board answers and runs at 50 Hz |
| `mic` | `signal OK` (only if you fitted the microphone) |

If a device is missing, check its 4 wires (SDA, SCL, 3V3, GND) before going on.

---

## 5. Put the legs on (calibration)

The servos must be at a known angle **before** you screw the legs on, or the robot will stand crooked.

1. With servo power on, type: `all 90`. All 8 servos move to 90°, the middle.
2. Now attach the legs so that:
   - **every hip** points **straight out to the side** of the body,
   - **every foot** is **level** (horizontal).
3. Type `rn st`. The robot should stand up straight on 4 legs.
4. A leg a few degrees off? Fix it in software, no screwdriver needed:
   ```
   subtrim 6 4        (servo 6 = L3, move it +4 degrees)
   subtrim            (shows all values)
   subtrim save       (prints a line to paste into include/config.h, so it stays after a restart)
   ```

---

## 6. Play with it

1. On your phone, join the Wi-Fi **`Coconut_Controller`**, password **`AP_PASS`** from `include/config.h`.
2. The web app usually opens by itself. If not, open **http://192.168.4.1**.
3. Try **Stand**, **Wave Left**, **Wave Right**, **Dance**, and the arrows to walk.

Or from the serial monitor: `rn st` (stand), `rn wv` (wave), `rn cpg` (smooth walk), `rn rs` (rest), `stop`.

**Make your own moves, no code:** open **http://192.168.4.1/studio**. Pose the legs with sliders, chain the poses into a move, save it, and put it on a controller button. The robot checks every move itself, so you cannot break the servos from there.

**Got a Stadia controller (Bluetooth mode)?** Hold the **Stadia button + Y** for 2 seconds. The robot pairs with it by itself. Left stick walks, A stands, L1/R1 wave. Type `pad` in the serial monitor to check the connection. The full button list is at the top of `include/gamepad/stadia-ble.h`.

---

## 7. Rules that keep the servos alive

We learned these the hard way (two front-left and rear-right feet broke):

1. **Do not bend the legs by hand**, powered or not. Forcing a servo backwards strips its plastic gears.
2. **New moves must glide, not jump.** A servo told to jump far in one go hits the floor at full speed under the robot's weight. Use `smoothMoveServosTo()` (see `include/movements/movement-common.h`).
3. **Test new moves with the robot lifted** off the table first.
4. **Do not change the pulse limits** (`SERVO_MIN_PULSE_US` / `SERVO_MAX_PULSE_US` in `include/config.h`). Wider limits push the servos into their internal end-stop.
5. **Check how hard a move is on the servos**, on your laptop, no robot needed:
   ```bash
   tools/servo_stress/run.sh
   ```
   It replays every move and ranks the servos. Higher number = more abuse.
6. **Check the safety rules** after changing moves, the servo code or the Studio (laptop, a few seconds):
   ```bash
   tools/property_tests/run.sh
   ```
   It tries hundreds of random cases against rules like "a pulse never leaves the safe range" and "waking up is gentle". Everything must say `PASS`. New to the idea? Read [`tools/property_tests/README.md`](tools/property_tests/README.md).

---

## 8. If something goes wrong

| Problem | Try this |
| --- | --- |
| The robot restarts when the servos move | Servo power is too weak, or it is coming from the XIAO. Use the separate 5–6 V converter, and connect the grounds. |
| `i2c` finds nothing | SDA and SCL swapped, or a missing 3V3 / GND wire. |
| A servo moves the wrong leg | It is in the wrong PCA9685 channel. Check the table in section 2. |
| Web page is blank or does not open | Make sure the phone is on `Coconut_Controller`, then open http://192.168.4.1 by hand. Turn off mobile data if it keeps leaving. |
| Upload fails | Wrong port, or another program (serial monitor) is using it: close it and try again. Hold the XIAO's **B** (boot) button while plugging in USB if it still fails. |
| A servo buzzes or gets hot while standing | Its leg is pressing on something, or it is a few degrees off: adjust with `subtrim`. |
| I changed something and now it is worse | Go back in time: see section 8b. |

---

## 8b. Save points: how to undo anything

A **save point** (git calls it a *commit*) is a photo of the whole project. Take one every time something works, and you can always go back. It needs no internet.

**The save loop** (VS Code terminal, inside this folder):

```bash
git status                  # which files did I change since the last save point?
git diff                    # show me the exact lines I changed
pio run -e esp32dev         # does it still build? (-e names the board; this builds only, it does not upload)
git add -A                  # put every change into the next save point
git commit -m "what I changed and why"
```

**Undo recipes**

| I want to… | Type this |
| --- | --- |
| see all save points | `git log --oneline` |
| see what one save point changed | `git show <id>` (the id is the 7 letters at the start of a `git log --oneline` line) |
| throw away my unsaved edits in one file (⚠️ they are gone for good) | `git restore include/config.h` |
| get one file back as it was at an older save point | `git restore --source=baseline include/movements/static-poses.h` |
| undo a whole save point, but keep the history | `git revert <id>` |
| look at an old version without changing anything (save or restore your edits first) | `git switch --detach baseline`, then `git switch main` to come back |
| try a risky idea safely | `git switch -c try-my-idea`. If it goes wrong: `git switch main`, nothing is lost. |
| name a version that worked on the real robot | `git tag robot-ok-1` |

**Two habits that make it work**

1. **One idea per save point, and write the reason.** "Wave top 165 deg: feet R4/L3 kept breaking" is a message you will thank yourself for next year.
2. **A tag is a promise.** `baseline` only means "it builds". When a version has been tested on the real robot and behaved, tag it `robot-ok-1`, `robot-ok-2`, ... If the robot misbehaves after an upload, go back to the last `robot-ok` version and upload that one.

**What git cannot save**

* Moves you make in the Studio live **inside the robot's own memory**, not in these files. Screenshot your best ones.
* Hardware changes (a replaced servo, a moved battery). Write them in `CHANGELOG.md`.
* Never write an API key or password into a file: it would sit in every save point for ever. The Gemini key stays in `export GEMINI_API_KEY=...`.

---

## 9. What to read next

| File | What is inside |
| --- | --- |
| [`CODE_MAP.md`](CODE_MAP.md) | **How the code is organised**, and where to change what ("I want to change… → file") |
| [`learn/coconut-quiz.html`](learn/coconut-quiz.html) | **Quiz + explainers + coding challenges.** Open it in a browser to test what you learned |
| [`README.md`](README.md) | **The map**: what Coconut can do, with one short section per topic |
| [`docs/`](docs/) | **One page per topic**: [electronics](docs/electronics.md), [firmware & serial commands](docs/firmware.md), [robotics math](docs/robotics-math.md), [gaits & moves](docs/gaits.md), [web app & API](docs/web-and-api.md), [voice & AI](docs/voice-and-ai.md), [controllers](docs/controllers.md) |
| [`debug/README.md`](debug/README.md) | Every problem we hit while building, and how we fixed it |
| [`CHANGELOG.md`](CHANGELOG.md) | What changed, and when |
| [`include/config.h`](include/config.h) | **Every setting in one file**: pins, Wi-Fi name, servo limits, timings |
| [`include/movements/`](include/movements/) | All the poses and walks. The best place to start changing things |
| [`extras/`](extras/README.md) | Parked add-ons you do not need (glasses, Gemini voice, ...) |

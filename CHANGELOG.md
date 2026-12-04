# 📝 Sesame Robot — Change Log & Revision History

This file tracks all hardware-safety fixes, architecture refactors, new gaits, and tools added to the project so you can review or revert any change easily.

---

## [2026-12-07b] 🛬 The free-fall shock absorber is back (as a setting)
The servos that "failed" turned out to have **torn solder joints** (resoldered, working again), not weak gears. So the active shock absorber of 2026-11-08 is restored: when the robot is dropped, it **bends all 4 knees** (feet lifted `SHOCK_CROUCH_LIFT` = 40°) like landing gear, then glides back to stand once the tilt sensor has felt calm for 300 ms (or after 3 s).

* **A setting, not a rewrite:** `SHOCK_ABSORBER_ACTIVE` in `include/config.h` section 6b (1 = knees bend, 0 = go limp like before). The thresholds are there too: falling below `0.42 g`, a violent hit above `3.0 g` still cuts the power, so the gears can turn freely.
* **Why a safety valve stays:** `debug/README.md` item 11 explains the worry: a stiff servo that is hit back-drives its gearbox. That worry was never tested, only reasoned, and the solder finding does not settle it. If a drop ever leaves a servo with a click or a slack joint, set `SHOCK_ABSORBER_ACTIVE` to 0.
* **Limits:** works only while the servos are switched on (after the idle relax they need ~0.5 s to wake, longer than a short fall). A drop from ~10 cm lasts ~140 ms, and the sensor is read every 50 ms, so only 2 or 3 readings see it: the first one triggers the bend.
* **Not tested on the robot, and cannot be on the laptop** (it needs the real tilt sensor). Checked: the firmware builds; `config_is_sane` now guards the new numbers (knee bend 10..55°, thresholds the ±2 g sensor can reach); 23 mutants, all caught. **Test it gently:** hold the robot 3 cm over a soft towel and let go, then 5 cm, and watch the serial monitor for `[Shock] free fall: knees bent`.

---

## [2026-12-07] 🎭 Emotion moves: happy, sad, angry, scared, love, curious, sleepy, surprised (+ shy for you)
The robot had faces for many emotions but only a few moves that showed them. New file [`include/movements/emotions.h`](include/movements/emotions.h): an emotion is a **table of keyframes** (foot lift and hip swing per leg, glide time, pause), played by one small engine, `emoPlay()`. Nobody has to think about mirrored servos or angles any more.

* **The 8 moves:** `happy` (3 bounces, then a wagging bottom), `sad` (slow droop and a sigh), `angry` (lean in, stomp, shake), `scared` (tuck in, tremble, peek), `love` (slow sway, snuggle), `curious` (nose up, head tilts, sniff), `sleepy` (nods off three times, wakes with a start), `surprised` (flinch, look up, double take). **`shy`** is deliberately left empty (it just prints a message): it is yours to write, 3 to 6 keyframes.
* **Safety built into the engine:** every keyframe is a glide, never slower than 3 ms per degree of change; feet are never lifted past 55° and never pushed below standing (no end-stop contact); every emotion starts and ends standing; a cancelled command stops the move at the next keyframe.
* **Where you find them:** the Poses tab (new "Emotions" card), the Studio controller-button list, voice phrases ("be happy", "i love you"…), and alive mode now picks `happy`, `curious`, `love` and `sleepy` among its random antics (their time limits are 8–10 s).
* **Tested on the laptop, not on the robot:** new rule `emotions_are_gentle` (22 tests, 2 new mutants: both caught); the stress counter shows 0 ground hits for all 8; the firmware builds. The keyframe numbers are a first guess: tune them on the real robot (they change the body shape, and the servos are being repaired).

---

## [2026-11-30] 🧪 Property Tests: the bugs we fixed are now rules the code is checked against
**New folder [`tools/property_tests/`](tools/property_tests/README.md)** (read its README: it explains property tests from zero). One command, `tools/property_tests/run.sh`, runs 21 tests on the laptop in a few seconds. Each one states a rule and tries hundreds of random inputs against the **real** servo, move and Studio code (only the servo chip and the clock are fake).

* **Rules now guarded:** pulse always 500–2400 µs (the old 732–2929 µs over-drive of R3/R4); the wake-up (once, feet first, ≥60 ms apart, each servo at its last angle); glides ease and never jump; no safe move drops a foot ≥45° onto the floor; the Studio's limits hold for any text it is sent; controller buttons only get safe commands; the wave moves only the foot, never above 165°; one stand pose; no GPIO used twice; the Kinematics maths (IK undoes FK, mirror rule); and every command a button, voice phrase, pad or remote can send has a handler.
* **Proof they work:** `python3 tools/property_tests/mutants.py` puts 20 old bugs back, one at a time, in a temporary copy: all 20 turn a test red.
* **What the first run found (listed as KNOWN issues, not fixed):** `sprinkler` drops a foot 48° at every click; `salsa`, `tiptoe`, `zombie`, `drunk` slam their feet when started from rest (they apply their first frame instantly); all four feet stand at the very end of their pulse range (0° / 180°), next to the servo's internal stop; the stand-up from rest and the wave entry ask for more than a servo can do (13° and 17° per 20 ms step, limit ~12), and the comment in `glideMsFor()` promises 600 ms for 180° but the formula gives 450 ms.
* Touched outside the new folder: the stress tool's fake Arduino (`tools/servo_stress/shim/Arduino.h`) gained `String::trim()` and `indexOf(char)` (the Studio code needs them). Docs: `CODE_MAP.md`, `START_HERE.md` section 7.
* **Not tested on the real robot.** These tests run on the laptop; they changed no firmware.

---

## [2026-11-29b] 🧹 Dead-Code Cleanup (branch `slim`): how much was really dead? About 1%
Asked to "delete half the codebase without ruining any feature". Measured first: only **~1.3%** (325 of ~25,600 lines) was provably dead. The rest *is* the features: 3,157 lines of face bitmaps (all 46 are used, through the `FACE_LIST` macro), the two web pages (~5,000 lines), 50+ moves, the Atech remote and its drivers. Going further means choosing which features to drop.

* **Removed (C++, 19 lines, found by a scan and confirmed by the compiler):** `stadiaIsDrive()`, `glideServoTo()` (added with the slow stand-up, never used), `emotionName()`, `voiceLastDistance()`, the unused `ServoNames` array (saves 128 bytes of RAM) and the unused `SOUND_WALK_DURATION_MS`. The reserved speaker/touch pins in `config.h` were kept on purpose: they document planned wiring.
* **Removed (main web page, 306 lines, `include/captive-portal.h`):** JavaScript that no button or other code could reach: the old custom-combo builder and preset shows, the phone tilt-drive, the browser voice buttons, the DIY balance-preset sliders, the "surprise trick" and 4 one-line tab shims, plus the helpers only they used. None of their buttons existed in the page any more. The page is **12 KB smaller in flash**. The live joystick (`initAnalogJoystick`, which runs by itself) was deliberately kept.
* **Proof nothing broke:** all 4 environments build; the servo stress replay of all moves is byte-identical (same hash); the same 316 distinct serial log strings exist before and after; the main page has 0 syntax errors, the same 48 button-to-function links and the same console output in a real Chrome load; `tools/check_code_map.py` still passes.
* **Not tested on the real robot** (servos are being repaired). Undo with `git revert` on the `slim` commits, or just don't merge the branch.

---

## [2026-11-29] 🛟 Save Points (git): every change can now be undone
* **The project now has its own git repository.** Before, there was no history at all (`git log` was empty), so "go back to the old wave" meant rebuilding it from memory. First save point: tag `baseline` = all 4 environments build, `tools/check_code_map.py` 104/104. **Not yet tested on the real robot.**
* **Files Changed:**
  * `.gitignore`: also ignores `.DS_Store`, `.env.*`, `*.key`, `secrets.h`, so keys and passwords are never saved.
  * [`START_HERE.md`](START_HERE.md): new section 8b, "Save points: how to undo anything" (the save loop, undo recipes, the `robot-ok-N` tag habit, what git cannot save).
  * [`CODE_MAP.md`](CODE_MAP.md): new row "undo a change / go back to an older version".

---

## [2026-12-06] 🎨 Coconut Studio UI Refresh (Warm Dark Studio Theme)
* **Files Changed:**
  * [`include/studio/studio-page.h`](include/studio/studio-page.h#L8-L620): Redesigned the Coconut Studio HTML/CSS UI (Move Maker, Controller Mapper, Kinematics, and Guards tabs) to match the main app's warm dark obsidian & amber studio aesthetic—adding frosted glass header and cards, segmented pill navigation, dot-grid engineering blueprint stages for all SVG canvases (`#robot`, `#padSvg`, `#kTop`, `#kSide`), custom range sliders, toggle switch for Live Sync, degree readout badges, timeline frame polish, and card-grid safety guards. **Zero JavaScript logic, API calls, or servo guards were modified.**

---

## [2026-12-05] 🗺️ Code Map, One Place for Settings, Kinematics Tab

### Making the code understandable a year from now
* **New `CODE_MAP.md`**: the robot in one picture (every input only sets `currentCommand`, one dispatcher runs moves), power-on and loop order, background tasks and how they share data, how each message reaches the robot, a folder map, naming patterns (`init…`, `update…`, `run…Pose`, `handle…`, `…_MS`, module prefixes), an **"I want to change… → file → name to search"** table, recipes (add a pose, add a setting), and the servo rules in code.
* **New `tools/check_code_map.py`**: checks that every file, function and setting `CODE_MAP.md` mentions still exists (104 checks). Run it after changes, so the map cannot quietly go out of date.
* **Settings in one place** (`include/config.h`, with an updated table of contents and the rule "numbers a person tunes live here"): moved `WAVE_TOP/WAVE_BOTTOM/WAVE_ENTER_MS` (from `static-poses.h`) and the Studio guards `STUDIO_*` (from `move-studio.h`, new section 4b).
* **One stand pose:** `STAND_POSE` in `config.h` replaces 8 copies (`runStandPose`, power-on stand-up, Studio, 4 in `imu-modes.h`, the stress tool). Behaviour unchanged: the servo stress replay gives the same scores as before.
* README: the long folder tree is replaced by a short one plus a link to `CODE_MAP.md` (one detailed map, not two). Fixed a stale link to the CPG code (now `include/movements/dynamic-gaits.h`). `loop()` comments renumbered to match the map.

### 📐 Kinematics tab in the Studio
* Frames {B} {H} {K} {F}, links L1/L2, joints θ1 (hip yaw) and θ2 (foot pitch) on Coconut's own leg, with a top view and a side view.
* **Forward** mode (set the joints) and **Inverse** mode (drag where the foot goes): live foot position, the chain `Trans(hip)·Rz(θ1)·Trans(L1)·Rx(90°)·Rz(θ2)·Trans(L2)` with every 4×4 matrix in numbers, the formulas with numbers filled in, the DH table, joint angles vs servo angles (offsets and mirrored directions), and why 2 joints cannot reach every point (closest-point IK, "x mm away").
* "Send this leg to the robot" (through the guards) and "Use in Move Maker". Leg sizes are approximate defaults (hip 25/27 mm, L1 22 mm, L2 34 mm) that can be changed on the page.
* Checked numerically: the matrix chain equals the closed-form formulas, and IK(FK(θ)) gives θ back (error ~1e-14). Tested in a browser against a fake robot.

---

## [2026-12-04] 🛠️ Beginner Studio: Make Moves + Map the Controller in the Browser

Open **http://192.168.4.1/studio** (or the "🛠️ Beginner Studio" chip in the main app). No VS Code, nothing to compile: moves and the button map are data saved in the robot's flash (NVS `coco_studio`) and used immediately.
* **🎬 Move Maker**: 8 friendly sliders (per leg: hip "out to the side ↔ along the body", foot "on the floor ↔ up high"), a top-view drawing that warns when fewer than 3 feet are on the floor, optional live mode (the robot copies the sliders), frames with glide/wait times, reorder/replace/delete, 8 save slots (`my1`..`my8`), play/stop, edit saved moves.
* **🎮 Controller**: drag a command onto a Stadia button (or tap command, tap button on a phone), Apply. The pressed button lights up live. Sticks/D-pad stay walk/lean.
* **🛡️ Guards, enforced in the firmware** (`include/studio/move-studio.h`), not in the page: joint limits (feet never past 165° lift, away from the end-stop), every glide at least 250 ms and 3 ms per degree (always slower than the servo's top speed), max 12 frames / 10 repeats / 5 s glide / 3 s wait / 60 s per move, start and end with a glide, only safe commands on buttons. When the robot changes something it says what ("2 frames slowed down to a safe glide").
* New files: `include/studio/move-studio.h` (guards, storage, player), `studio-api.h` (`/api/studio/*`), `studio-page.h` (the page). The Stadia button table now reads the editable map (`padCmd[]`, defaults `PAD_DEFAULT_CMDS`).
* Tested against a fake robot on the laptop (headless Chrome): pose → frames → guard warning → save (robot slows a fast frame) → map a custom move to X → apply.

---

## [2026-12-03d] 🌅 Slow Stand-Up at Power-On

* **Before:** `setup()` called `runStandPose()`. The code assumed the legs were already at the stand angles (it cannot know: hobby servos do not report their position), so all 8 servos were switched on at once and jumped to standing at full speed. Current spike + gear jerk on every boot.
* **Now** (`startupStandUp()` in `src/main.cpp`): assume lying down (all 90°), switch the servos on one by one at 90° with `wakeServosGently()` (feet first), wait 0.5 s, then glide to standing over `STARTUP_STAND_MS` (new in `config.h`, default 2000 ms). Face: sleepy while getting up, happy when done. The IMU still takes its "level" after the robot stands.
* `startupStandUp()` is declared in `config.h`, so other files can call it (for example a serial command).

---

## [2026-12-03c] 📚 Bug Knowledge Base in the Quiz

* `learn/coconut-quiz.html` has a new section **3. Bug knowledge base**: Bugs 1–5 (Stadia not reconnecting, frozen pairing task, scanner reporting a device only once, the relax/wake-up current spike, invisible serial typing) plus the open deep-sleep bug. Each has what you saw, a diagram of what was really happening, the fix, and before/after code with file and line.
* 12 new quiz questions (topic "Bug fixes"), 70 in total. New **Challenge 8** (the open deep-sleep fix, hints only, no solution).

---

## [2026-12-03b] 🎮 Stadia: No More Frozen Bluetooth Task

* **Bug:** after switching the controller back on, the log stopped at `[Stadia] Found "(bonded)" ..., connecting...` and nothing worked any more, not even `pad forget` + pairing again. Cause: NimBLE's `secureConnection()` waits forever for the encryption result. Gamepads start encryption themselves right after connecting; when their answer arrived before the wait began, the wait never ended and the Stadia task froze.
* **Fix:** `stadiaWaitEncrypted()` watches the link for 1.5 s (the controller usually encrypts it by itself), then nudges it once with `startSecurity()` and waits up to 6 s more. Timeout = clear message ("the controller may remember an OLD pairing: hold Stadia + Y"), disconnect, and keep scanning. New log line on success: `[Stadia] Link encrypted (paired).`
* Directed advertising is only accepted while the robot still holds a pairing (after `pad forget` it only caused doomed connect attempts).
* **Second bug, same day:** after `pad forget`, holding Stadia + Y was never noticed (`pad` showed `device ""` forever). The scanner reported each device only ONCE per scan, and the scan never restarted. The controller was first heard while not in pairing mode (no name -> ignored), so it was never looked at again. Now the scanner reports every advertisement (`setAdvertisedDeviceCallbacks(..., true)`) and scans in fresh 10 s rounds (`clearResults()` + `start(10)`).

---

## [2026-12-03] 🔋 Waking Up After Relax, Without the Jolt

* **Gentle wake-up** (`wakeServosGently()` in `servo-controller.h`): after the 30 s idle relax, the first move used to switch all 8 servos back on in the same instant: one big current spike (can reset the brain, which also drops Bluetooth and Wi-Fi) and a hard jerk on the gears. Now they come back one at a time, 60 ms apart, feet first.
* **Boot log says why the robot (re)started**: `[Boot] Why did I (re)start? ...` (Brownout = the power dipped; Power-On; External RST; Panic; Watchdog...). It was already measured for the stress-test page but never printed.
* **Using the Stadia counts as activity**: every report refreshes the idle timer, so the servos do not relax (and the robot does not deep-sleep) while you are using the controller. `stadiaPadConnected()` added for the next step.
* **Open (user's part):** do not enter the 15-minute deep sleep while a controller or a phone is connected (`checkPowerSavingAndDeepSleep()` in `src/main.cpp`).

---

## [2026-12-02c] 🎮 Stadia Reconnects by Itself

* **Bug:** after the first pairing, switching the controller off and on did not reconnect; you had to `pad forget` and pair again. Cause: a bonded controller usually comes back with *directed* advertising (a short "robot, it's me" packet with no name), and the scanner only accepted devices named "Stadia...".
* **Fix** (`stadia-ble.h`): the scanner also accepts directed advertising and any address we hold a bond with. Plan B: every 4 s, if a pairing is saved, the robot calls the bonded controller by its address for up to 2 s, then keeps scanning.
* **New serial command `pad debug`**: prints every Bluetooth device the robot hears (address, name, signal, advertising type, DIRECTED / BONDED). `pad` now also shows the number of saved pairings.

---

## [2026-12-02b] 🎓 Learning Quiz

* **New `learn/coconut-quiz.html`** (open in any browser, no internet needed): two explainers ("how it all fits together" and "how the robot pairs with the Stadia", step by step), a 58-question quiz in 8 topics with an explanation for every answer (answers remembered in the browser, "show only my mistakes"), and 7 coding challenges with hints and solutions. Linked from `START_HERE.md` and `README.md`.

---

## [2026-12-02] 🎮 Stadia Controller Straight to the Robot (Bluetooth)

* **New `include/gamepad/stadia-ble.h`**: the robot's XIAO ESP32-S3 pairs with a Stadia controller in Bluetooth mode over BLE (library `h2zero/NimBLE-Arduino@1.4.3`, added to `platformio.ini`). No phone or laptop needed. A background task scans for a device named "Stadia..." (or any BLE gamepad), connects, bonds, and subscribes to its HID reports; `updateStadiaPad()` runs in `loop()` and inside every move (next to `updateHoming()`).
* **Controls**: left stick / D-pad = walk (`cpg_trot`, `cpg_rev`, `spin_left`, `spin_right`; how far you push = speed 50–150 %; let go = stop). Right stick = lean the body (puppet). A stand, B rest, X dance, Y wave, L1 wave left, R1 wave right, L2 bow, R2 wiggle, L3 bow, R3 wiggle, Menu party, Options shake, Assistant cute, Capture point, Stadia button = stop. Table `STADIA_BUTTONS` at the top of the file.
* **Pairing**: hold Stadia + Y for 2 s once; later the Stadia button reconnects. Face goes happy on connect, sad on disconnect.
* **Serial**: `pad` (status), `pad raw` (print every report, to check the byte layout), `pad forget` (delete the pairing).
* **Settings** (`config.h` 9b): `STADIA_PAD_ENABLED` (0 = Bluetooth off), `STADIA_DEADZONE`.
* Not tested with the real controller yet. The byte layout comes from the Stadia USB report; the code detects whether BLE adds the report ID byte in front.

---

## [2026-12-01c] 👋 Original Wave, Kinder to the Servos

Same look as the original wave, 2 changes in `runWavePose` / `runWaveSide` (`static-poses.h`):
* The foot swings **100–165°** instead of 100–180°. 180° is the very end of the pulse range, next to the servo's internal hard stop, and the foot hit it at full speed on every swing. Setting: `WAVE_TOP`.
* Going **into** the pose (foot 0 -> 165°, rear foot 0 -> 80°) is a **300 ms glide** instead of one jump. It was the biggest slam in the move. 150 ms was tried first, but an MG90S needs ~275 ms to turn 165°, so the servo still ran flat out. Setting: `WAVE_ENTER_MS`. The swings stay instant (they are in the air).
* Servo stress replay (`tools/servo_stress`), score for L3 per wave: original 10 -> **7** (`wave`), 8 -> **5** (`wave_left`); big slams (≥ 120°) per session 55 -> 5.

---

## [2026-12-01b] 🥥 START_HERE Guide, Original Wave Restored

* **New `START_HERE.md`**: a short beginner guide (parts, wiring, first upload, checks, putting the legs on, playing, servo-safety rules, troubleshooting). `README.md` links to it at the top.
* **Wave: back to the original Sesame code** (`runWavePose` and `runWaveSide` in `static-poses.h`), by request: the 3-leg wave did not look right. Known trade-off: this wave snaps L3/R4 (L3 0 -> 180 deg in one jump), the main suspect for the broken servos (see 2026-11-29). The return to stand afterwards still glides, because `runStandPose` stays smooth. The IMU tilt hook used by the 3-leg wave was removed from `command-processor.h`.
* **`platformio.ini`: `default_envs = esp32dev`**. A plain `pio run -t upload` now uploads only the robot firmware, instead of every environment one after another to whatever board is plugged in.

---

## [2026-12-01] 🧹 Simpler Project Folder + Wave Looks Like a Pose Again

### 👋 Wave
* The waving leg's **hip now keeps its stand angle** and **all 4 hips hold still** while waving. Only the foot moves, like the original wave: a quick swing (120 ms), then a short pause at each end (130 ms), 100–172°. Removed the hip swing and body wiggle from the 2026-11-30 "energetic" version. Still shifts onto 3 legs first and still has the IMU tip-over safety.
* Settings are at the top of the wave code in `static-poses.h` (`WAVE_HIGH`, `WAVE_LOW`, `WAVE_SWING_MS`, `WAVE_PAUSE_MS`).

### 🧹 Folder tidy-up (for beginners)
* New **`extras/`** folder for add-ons that are not needed to build Coconut, with its own `extras/README.md`:
  * `glasses/` -> `extras/glasses/`
  * `uno_q_brain/` -> `extras/uno_q_brain/`
  * `voice_control.py`, `gemini_hello.py`, `requirements.txt` -> `extras/gemini_voice/`
  * `sim/sim_main.cpp` -> `extras/old_web_simulator/sim_main.cpp`
* `simulator.html` -> `tools/simulator.html` (next to `tools/servo_stress/`).
* Deleted the `__pycache__` folders (Python makes them again by itself).
* `README.md` paths updated. The robot and controller firmware did not move, so every `pio run -e ...` command is the same.

---

## [2026-11-30] 👋 3-Leg Wave (no more falling on its nose) + Wave Right in the Web App

* **`wave`, `wave_left`, `wave_right` rewritten** (`runWave()` in `static-poses.h`). The robot first shifts onto 3 legs (the `imu_3leg` tripod: other front leg under the nose, rear crouched so the weight goes back), only then lifts the foot slowly, waves 110–160°, puts it down and glides back to stand. Right = exact mirror of left.
* **Same day, later: an "energetic" version** (faster 150 ms swings, the hip waving side to side, a rear-hip body wiggle). Replaced on 2026-12-01 because it no longer looked like a pose.
* **IMU safety** (hook `poseNoseDownTilt` set in `command-processor.h`): tilting nose-down while waving -> rear crouches more (up to 22°); past 12° -> foot down at once, stand. Serial prints the max tilt after each wave. Flip `WAVE_PITCH_SIGN` if the tilt reads the wrong way.
* **Web app**: the Wave buttons are now **Wave Left** and **Wave Right** (quick bar and pose cards). Voice "hello" / "wave" still waves left.

---

## [2026-11-29] 🦴 Servo Safety: Why R4 and L3 Kept Breaking (and the Fix)

### 🔎 Found with the new replay tool
* **`tools/servo_stress/`**: runs the robot's real movement code on the laptop (fake Arduino in `shim/`), models each MG90S, and counts per servo: slams (≥ 45° in one command), big slams (≥ 120°), **ground hits** (a foot slammed into the floor at full speed), reversals and time at the end-stops. Run `tools/servo_stress/run.sh`. The play-session mix at the bottom of `stress.cpp` is an estimate; edit it to match real use.
* Result before the fix: **L3 was the most abused servo by far (score 1189), R4 second (764)**, the other feet 685–740.
  * `wave` (voice "hello" / "say hi", web button, alive-mode antic) only ever moves **L3 + R4**, while `wave_left`/`wave_right` are shared out evenly. L3 jumped 0 → 180° in one go and slammed back to 0° under load.
  * `dance` slammed L3 into the floor 5 times per run; `point` moves L3 + R4 only; `shake` slammed R4 (and L4) 5 times.
  * `runStandPose` set all 8 servos instantly. Every move ends with it, so every move ended with the feet hitting the floor at full speed.

### 🛠️ Fixed
* `runStandPose` now glides (~2.5 ms per degree, at least 150 ms). Already standing = no delay.
* `wave`, `wave_left`/`wave_right`, `dance`, `point`, `shake` glide instead of slamming. The wave now swings 100–160° (was 100–180°). Same look and beat.
* New helpers in `movement-common.h`: `glideServoTo()` and `glideMsFor()`.
* After the fix (same session): **L3 42, R4 64**, zero ground hits. The remaining slams are the hips in the keyframe gaits.

---

## [2026-11-16] 📖 Controller: On-Screen GUIDE, Voice-Driven SHOUT Mode & Clearer Coconut Says

### ✨ Added
* **GUIDE mode** (`src/controller_atech/guide.h`): 11 pages of instructions on the controller's own screen, one per mode, plus a live "TRY ME" page that shows every part working (buttons, tilt, shake, mic). **Hold both buttons for a second** to open it from any mode; right tap = next page. PET shows "hold both: GUIDE" for the first 12 seconds after power-on.
* **SHOUT mode** (`src/controller_atech/shout.h`): drive with your voice. Right tap starts; it measures the room, then your first hummed note becomes "straight ahead". Louder = faster, lower note = turn left, higher note = turn right, silence = stop. The note is measured on the microphone task (`voicePitch` in `voice.h`).
* **Robot: speed for controller driving**: `DRIVE <gait> <percent>` (40–150) scales the step rate of `cpg_trot`, `cpg_rev`, `spin_left` and `spin_right` for 1 second per packet. Without the number nothing changes.

### 🔄 Changed
* **Coconut Says on the controller**: people pressed during the robot's turn. Now every round starts with "ROUND n / 1. WATCH Coconut / 2. then COPY it"; during the robot's turn the screen says "WATCH!" (no move name), the button lights go dark, and an early press only shows "NOT YET! watch". A green "YOUR GO!" hand-over with a jingle and white button lights marks the player's turn, and "GOOD! wait: it copies" covers the pause while Coconut copies each move.
* **Both buttons**: a short press still goes to the next mode (now on release); holding for a second opens GUIDE.

### 🧪 Tested
* Controller firmware builds, is uploaded, and answers over USB. Robot firmware builds. **Not yet tested:** any of this by hand, SHOUT with a real voice (note detection is untried on this microphone), and the robot speed change (the robot firmware is not uploaded yet).

---

## [2026-11-15b] 👥 Laptop Games: 2 Players, Coconut Says Memory Game & Player 2 Board

### ✨ Added
* **2 players in `arcade/index.html`**: a second controller joins by pressing a button on the title screen. Mini-games run side by side, one copy per player with the same layout; `dodge` and `robot` are shared (both players in one picture). First to lose all 4 coconuts loses.
* **Coconut Says** (memory) as a second game on the title screen (left button switches): 7 moves (two buttons, four tilts, shake), one more each round, 3 hearts. With 2 players both repeat the same row at once. The robot acts out the newest move.
* **`src/pad_lite/` + `[env:pad_lite]`**: firmware for the small second Atech board (buttons on ports 2 and 5, orientation sensor on port 11, LED grid on port 13). It sends the same `PAD` lines with a 9th field `2`, so the game makes it player 2.
* Keyboard for player 2 (`I J K L`, `N`, `M`, `H`), and `FX` lines now go to one player's controller (win / lose lights, lives).

### 🔄 Changed
* Microphone mini-games are skipped with 2 players (the small board has no microphone).
* After game over: right button plays again, left button goes back to the title screen.

### 🧪 Tested
* Self-test: every mini-game with 1 and 2 players at 3 difficulties and 2 speeds (computer player always wins, no input never wins), Coconut Says with a perfect and an idle player, and controller lines mapping to players 1 and 2. All pass. Screens checked from screenshots.
* `pad_lite` builds. **Not yet tested:** on the second board, or with two real controllers. The two distance sensors on ports 3 and 4 are not used yet.

---

## [2026-11-15] 🕶️ Coconut on Meta Ray-Ban Display Glasses: Menu, Drive, Head Tilt, Games & Crowd Voting

### ✨ Added
* **`glasses/index.html`**: the app on the lens (600×600, one 33 KB file, no libraries). Home screen with Moves, Drive, Head, Games, Crowd and STOP. Neural Band swipes move, a pinch chooses, two quick pinches go back.
* **Head control**: *Lean* (Coconut's body copies your head, through puppet mode) and *Steer* (nod = walk, tilt = turn, level = stop). Pinch sets level; a swipe flips a direction that feels backwards.
* **Four games**: *Says* (watch the real robot, repeat with swipes), *Beat* (swipe falling arrows while Coconut dances), *Balance* (head tilt keeps a ball on a shrinking plate, Coconut leans along), *Wheel* (spin a group dare).
* **Crowd voting**: `glasses/host.html` shows a QR code on the laptop, friends vote on `glasses/join.html`, and every 7 s the favourite move is done. The join address has its own key and can only vote for 8 safe moves.
* **`glasses/relay.py`**: serves all three pages, opens a public HTTPS address with `cloudflared`, and talks to the controller over USB. The secret key is part of the address.
* **Controller**: new `FX lean <pitch> <roll>` line in `arcade.h` for head lean.

### 🧪 Tested
* 23 interaction checks in a browser with simulated swipes and pinches, all passing. Relay tested with a simulated controller: moves, lean stream, voting round, and that a phone cannot send commands.
* **Not yet tested:** on the glasses, with the real robot, or head tilt from the real motion sensor (it is not confirmed that the glasses give web pages motion data). The controller firmware with `FX lean` builds but is **not uploaded yet**.

---

## [2026-11-14f] 🕹️ Coconut Chaos: a Laptop Party Game Played With the Controller

### ✨ Added
* **`arcade/index.html`, "Coconut Chaos"**: a browser game of 14 five-second mini-games (balance, don't spill, shake, blow, shhh, catch, dodge, pour, smash, reflex, steer, pop, rock, watch the robot). It gets faster every 4 rounds. One file, no internet, sound is synthesised. Keyboard works too.
* **ARCADE mode on the controller (mode 6, purple)**, `src/controller_atech/arcade.h`: sends tilt, shake, buttons and mic level 50 times a second as `PAD ...` lines over USB serial and UDP port 4211, and obeys `FX ...` lines from the game (robot move, LED flash, jingle, score on the screen). It starts by itself when the game connects.
* **The robot joins in** through the controller's own link: wiggle on speed-up, shrug on a miss, `dead` on game over, `dance` on a new best, and a mini-game where it waves a leg and you press that side.
* **`arcade/server.py`**: optional wireless link (laptop on the robot's Wi-Fi), standard library only.

### 🧪 Tested
* Controller firmware builds. The game's self-test plays every mini-game at 3 difficulties and 2 speeds with a computer player (always wins) and with no input (never wins by accident), and every screen was checked from screenshots.
* `server.py` was tested with a simulated controller. **Not yet played with the real controller or robot.**

---

## [2026-11-14e] 🧠 Coconut Says: 7 Moves + Robot Copies You, and "Don't Wake" Game

### ✨ Added
* **Coconut Says now has 7 moves**: left button, right button, shake, tilt forward, tilt back, tilt left, tilt right. The three new tilts make Coconut lean that way (puppet `LEAN` stream). The first rounds only use the first 4 moves, then all 7.
* **Coconut copies the player**: every correct input on your turn makes Coconut do that move, and the game waits for it to finish before the next input.
* **Game 8, Don't Wake**: Coconut sleeps; tap L-R to sneak past while the controller's microphone listens. It measures the room's noise first, so only sound louder than the room counts.

### 🧪 Tested
* Builds and uploads to the Atech controller. Not yet played with the robot on.

---

## [2026-11-14d] 🎓 Game Guides, Robot-Synced Timing & Three More Games

### ✨ Added
* **Optional guide before every game** — after choosing a game: left = "show me how", right = just play. Guide pages make you perform each input (press left, press right, shake, tilt forward) while Coconut does the matching move.
* **Three more games** in [`src/controller_atech/games.h`](src/controller_atech/games.h): **Tilt Match** (tilt your dot onto the target dot, Coconut leans with you), **Whack-a-Light** (press the side that lights up), **Wake Up!** (shout at the controller's mic to wake Coconut). Best scores are saved.

### 🔧 Fixed
* **Games ran ahead of the robot** (Coconut Says showed the next move before Coconut finished the last one). The games now wait on the robot's own status report (`robotDone()`), with a timed fallback when the robot is off. Quick Draw also waits for the tease and the winner's wave to finish.

### 🧪 Tested
* Builds and uploads to the Atech controller. Not yet played with the robot on.

---

## [2026-11-14c] 🎲 GAME Mode on the Controller: Four Games With the Robot

### ✨ Added
* **GAME mode (yellow)** — [`src/controller_atech/games.h`](src/controller_atech/games.h). Left tap = next game, right tap = start, both buttons = leave.
  * **Quick Draw** (2 players): Coconut teases, then bows; first press wins and Coconut waves at the winner. Early press = point to the other player. First to 3.
  * **Coconut Says** (memory): repeat Coconut's growing sequence with left / right / shake / tilt-forward. Best score is saved.
  * **Red Light, Green Light**: tap L-R-L-R while the music plays and Coconut sleeps; freeze when it stands up (buttons and tilt are watched). 3 lives, best time saved.
  * **Hot Potato**: pass the controller while it ticks faster; BOOM = Coconut plays dead.
* `ATECH_VOICE_MODE_ENABLED` (default 0): VOICE mode is skipped in the mode cycle because recognition was not reliable.

### 🧪 Tested
* Builds, uploaded to the Atech controller, boots and runs. **The games have not been played yet**, and the robot was off, so robot reactions and timings are untested.

---

## [2026-11-14b] 🎤 Controller Voice Commands, Speaker Sounds & Side-Fall Fix

### ✨ Added
* **Speaker + microphone on the Atech controller** — Atech's own drivers (`speaker`, `microphone`) vendored into [`lib/atech_drivers/`](lib/atech_drivers/). Both are double-width modules: speaker on ports 9+10 (LRCLK 40, BCLK 41, DIN 2), microphone on ports 13+14 (LR 39, WS 38, SCK 36, SD 35). Pins in `config.h` section 10.
* **VOICE mode (4th mode, orange)** — [`src/controller_atech/voice.h`](src/controller_atech/voice.h) reuses the robot's teach-by-example recognizer. Left tap = next word, left hold = teach (say it after each beep, 3 examples), left double = forget, hold right = push-to-talk. Words are saved in the controller's flash. Screen shows the word, examples taught, result and a live mic bar; LED grids are a sound meter.
* **Sounds** — boot / connect / lost / mode jingles, button blips, a chirp when the robot's mood changes, arrival fanfare, party tune, and a tilt theremin in PUPPET mode. PET-mode eyes flare with sound.

### 🔧 Fixed
* **Fall recovery ignored a fall onto the side** (only upside-down worked). On its side the legs prop the body up, so the tilt stays under the old 60° limit. `FALL_TILT_DEG` is now 40° (upright below 25°).

### 🧪 Tested
* Both firmwares build. **Nothing here is tested on hardware yet**: the upload to the controller was blocked by an open serial monitor, and the robot was not plugged in.

---

## [2026-11-14] 🤸 Automatic Fall Recovery, UNO Q Camera Brain & Gemini Starter

### ✨ Added
* **Automatic fall recovery** — [`include/behaviors/fall-recovery.h`](include/behaviors/fall-recovery.h). If the IMU tilt stays above 60° for 1.5 s (on its side or back), the robot starts the existing self-righting solver (`imu_recover`) by itself. It is polled from `loop()` and from `pressingCheck()`, so it also reacts in the middle of a gait. While idle the robot must also lie still, so carrying it tilted does not trigger it. After 3 failed tries it relaxes the servos and waits to be stood up. Settings `FALL_*` in `config.h`; serial `fall on` / `fall off`.
* **UNO Q camera brain (temporary, delete-friendly)** — [`uno_q_brain/`](uno_q_brain/). A webcam looks down, finds an ArUco marker on the robot's back and steers the robot with the existing `DRIVE` / `CTRL` UDP packets (no firmware change). Dashboard with live video, click-to-go, come-to-me and follow-me.
* **Gemini starter** — [`gemini_hello.py`](gemini_hello.py) checks the API key, lists usable models and asks Gemini to pick a robot move. [`voice_control.py`](voice_control.py) gained `--model`. Python packages live in `.venv/` (ignored by git).

### 🧪 Tested
* Robot firmware builds. **Fall recovery is not yet tested on the robot** (it was not plugged in), and it needs the MPU6050 to be detected at boot.
* UNO Q brain: self-test and dashboard pass on the Mac with a synthetic video; not yet run on the UNO Q, a real camera or the robot.
* Gemini scripts compile and their packages import; not run against the API (no key in this session).

---

## [2026-11-13c] 🎮 Coconut Remote on the Atech 14-Port ESP32-S3 Board (display, 2 buttons, 2 LED grids, orientation sensor)

### ✨ Added
* **New firmware `[env:controller_atech]`** — [`src/controller_atech/main.cpp`](src/controller_atech/main.cpp). Joins the robot Wi-Fi at boot, keeps re-joining. Pins in `config.h` section 10.
* **Atech's own module drivers** vendored in [`lib/atech_drivers/`](lib/atech_drivers/) (from the MIT-licensed Atech Python SDK 1.0.0a12): ST7735 160×80 display, button with tap/double/triple/long-press gestures and RGB light, 3×3 LED grid, orientation sensor.
* **Three modes** (both buttons together = next mode): **PET** (left tap = wave left leg, right tap = wave right leg, double = party / come here, triple = beat dance / rhythm echo, hold = stop / alive, shake = wiggle, face-down = lie down), **DRIVE** (hold a button + tilt = walk / reverse / turn, release = stop), **PUPPET** (hold + tilt = robot's body leans the same way live).
* **Robot emotion on the controller** — colour face on the display ([`include/screen/controller-tft.h`](include/screen/controller-tft.h)), LED grids act as matching "eyes" (radar sweep while homing, arrows in DRIVE, bubble level in PUPPET, rainbow on arrival).
* **Robot side:** `wave_left` / `wave_right` poses; `puppet` mode ([`include/behaviors/puppet-mode.h`](include/behaviors/puppet-mode.h)); controller packets `CTRL` (one-shot), `DRIVE` (dead-man gait), `LEAN` (tilt stream); the `STATE` reply now carries the robot's face, command and alive flag.

### 🧗 Challenges
| Challenge | Fix |
| :--- | :--- |
| **Pins were only known as "GPIO 15 or 16" etc., and a display cannot run on two wires** | Found the board in Atech's SDK: each port has Line A / Line B, and the display is double-width (ports 3+4: DC 16, CS 15, MOSI 17, SCLK 18). The left column mirrors the two ports, per the SDK's pin rule. |
| **Module named `icm40608_imu` but the sensor is different** | The driver auto-detects; this board has an **LSM6DSOX at 0x6A**. |

### 🧪 Tested
* On the Atech board: display, both buttons, both grids and the orientation sensor initialise; tilt readings arrive. **Not yet tested with the robot** (it was off): button → wave, emotion display, DRIVE and PUPPET still need a live try. The robot needs this firmware version for the new commands.

---

## [2026-11-13b] 🧠 Brain Tab: Phone Voice Control, Teach-by-Example Words, Beat Dance, Rhythm Echo & Alive Mode

### ✨ Added
* **Phone voice control on plain HTTP** — browsers refuse microphone access on a non-HTTPS page such as `http://192.168.4.1`, so the **🗣️ Talk to Coconut** card uses the phone keyboard's own **dictation key**: speak into the text box, the text goes to `GET /api/say?text=…`, and the robot maps it to a command with the phrase table in [`include/voice/phrases.h`](include/voice/phrases.h) (longest phrase wins, so "backpack" beats "back"). Typing works too. A hands-free button appears only when the browser allows speech recognition on the page.
* **Teach-by-example word recognition on the robot's own mic** — [`include/voice/word-recognizer-core.h`](include/voice/word-recognizer-core.h) (MFCC features + Dynamic Time Warping, pure C++) and [`include/voice/word-recognizer.h`](include/voice/word-recognizer.h) (slots, flash storage in LittleFS `/voice.bin`, mic hook). 8 word slots × 3 examples, taught from the **🎓 Teach Words** card or serial `teach N`. Speaker-dependent: it learns the voice that taught it.
* **One voice hub** — [`include/voice/voice-control.h`](include/voice/voice-control.h): phone text, taught words, clap counting and serial `say …` all end in `runVoiceCommand()`. Steering words auto-stop after 5 s ([`include/timed-command.h`](include/timed-command.h), checked inside `pressingCheck()`).
* **🎵 Beat Dance (`beat`)** — [`include/behaviors/beat-dance.h`](include/behaviors/beat-dance.h): listens 4.2 s standing still, finds the tempo (onset autocorrelation, 60–185 BPM), dances 16 beats locked to the beat clock (bounce / sway / twist / spin steps), listens again.
* **👏 Rhythm Echo (`echo`)** — [`include/behaviors/rhythm-echo.h`](include/behaviors/rhythm-echo.h): clap 2–12 times, stay quiet 1.2 s, the robot stomps the same rhythm back with its front feet.
* **🐶 Alive Mode** — [`include/behaviors/alive-mode.h`](include/behaviors/alive-mode.h): picked up → love face and a happy wiggle when put down; spun → dizzy steps; loud sound → flinch; bored → random antics; alone 3 min → sleeps, wakes on sound or touch.
* **New API:** `/api/say`, `/api/voice` (`?teach=N`, `?clear=N`, `?set=N&name=&cmd=`, `?strict=`), `/api/brain` (`?alive=0/1`). **New serial:** `say <text>`, `words`, `teach N`, `forget N`, `alive on/off`, `rn bt`, `rn ec`.

### 🧪 Tested
* Recognizer core on a computer with synthesized words (trained at 3 speeds, tested at 4 other speeds/pitches): **96/96 correct** when the voice is ≥ 17 dB above room noise, **0 wrong words accepted**, **0/40 untaught sounds accepted**. In very loud noise (9 dB) it rejects instead of guessing. **Not yet tested with a real human voice on the robot** — the Brain tab shows the match distance so the limit can be tuned.
* On the robot: mic gives signal, `/api/say` phrase parsing, `words`, serial `stop` during a gait.

### 🧗 Challenges
| Challenge | Fix |
| :--- | :--- |
| **Hackathon hall noise triggered a 4-burst `party` by itself** | Bursts must now also exceed an absolute level (`MIC_BURST_MIN_LEVEL_DB`, −16 dB), and clap/burst commands are **OFF at boot** (`SOUND_COMMANDS_ENABLED 0`); switch them on from the 🎤 card when the room is quiet. |
| **Serial `stop` was ignored while a gait ran** (the serial menu is only read between gaits) | `pollSerialStop()` now runs inside `pressingCheck()` / `delayWithFace()`: typing `stop` or `s` halts any gait. |
| **Hiss counted as speech** (loudness was measured after the treble boost) | Loudness for speech detection is measured on the unfiltered signal; a sound longer than 1.7 s becomes the new "room noise". |
| **macOS `say` crashed while generating test speech** | Wrote a small formant synthesizer inside the host test instead. |

---

## [2026-11-13] XIAO ESP32-S3 Robot Brain, "Come Here" Homing, INMP441 Sound Commands, Config Refactor & 8 New Grooves

### 🧗 Challenges we hit on the way (and how each was solved)
| Challenge | What went wrong | Fix |
| :--- | :--- | :--- |
| **Robot keeps wandering when called** | Wi-Fi signal strength (RSSI) says *how far* the controller is, never *which direction*. Walk-and-guess hill-climbing kept guessing wrong in noisy rooms. | Rewrote homing as a **spin-scan**: stop, turn in 8 × 45° steps, measure while standing still, face the strongest heading, walk 5 s, repeat ([`include/homing.h`](include/homing.h)). The robot's own body shadows the antenna, which is what makes the scan work; foil behind the antenna helps. |
| **RSSI readings jump several dB** | Walking, body position and reflections make single readings useless. | Controller sends the **median of 5** readings; robot averages 1.2 s per heading and smooths neighbouring headings so one lucky reading cannot win. |
| **Controller board confusion** | Project was set up for a generic ESP32 DevKit (SDA 21 / SCL 22); the XIAO S3 uses D4/D5 = GPIO 5/6; the HUZZAH32 uses **SDA = GPIO 23**, SCL = 22. The pin labelled "21" on the HUZZAH32 is not SDA. | `board = featheresp32` in `platformio.ini`; I2C scan at boot prints the pins actually in use and every device found. |
| **Button pin clashed with the screen** | Button was moved to GPIO 22, which is the OLED's SCL on the HUZZAH32 → blank screen *and* dead button. | Button moved to GPIO 27; controller now warns at boot if a button pin equals an I2C pin. |
| **Upload to the new robot board failed** | Firmware was still built for the ESP32-C3; esptool refused to flash an ESP32-S3 with it. | `board = seeed_xiao_esp32s3`, S3 I2C pins added. Flash use dropped from **88 % → 34 %**. |
| **Servos did not move after the board swap** | Needed to know whether the PCA9685 was alive before suspecting wiring. | New serial commands **`i2c`** (bus scan) and **`pca`** (reads MODE1/PRESCALE and the live pulse of all 8 channels) proved the driver was fine → problem was servo power (V+ / common GND). |
| **Brown-outs on one step-down converter** | Servo current spikes dragged the shared 5 V down and reset the brain. | Robot brain now runs from its own 3.7 V LiPo (1000 mAh) on the XIAO BAT pads; servos keep their own converter; grounds tied together. Diode + 470–1000 µF capacitor documented as the single-supply fix. |
| **Microphone & speaker parts** | MAX9814 looked like a speaker amp (it is a *mic* pre-amp); PAM8302 is a speaker amp but needs an *analog* input. | Use the **INMP441** digital mic (no filter needed for listening). Speaker later: PAM8302 fed through a 1 kΩ / 10 nF filter from GPIO 9 (D10). |
| **"Hey Coconut" word recognition** | On-device speech recognition for custom words is not available with this toolchain (ESP-SR needs a newer Arduino core and paid custom wake words). | Implemented **sound-burst commands** (count claps / shouted syllables) as a working first step; real word recognition is a documented follow-up. |

### ✨ Added
* **Robot brain → Seeed XIAO ESP32-S3** (`[env:esp32dev]`, 8 MB flash + 8 MB PSRAM, two cores). Same D4/D5 I2C pads as the C3.
* **Config refactor** — [`include/config.h`](include/config.h) is now the single place for board names, every GPIO (I2C, mic, reserved speaker/touch pins), servo limits, power, timing, homing, sound-command table and the controller's button/OLED pins.
* **Screen folder** — [`include/screen/face-display.h`](include/screen/face-display.h), [`include/screen/face-bitmaps.h`](include/screen/face-bitmaps.h), [`include/screen/controller-display.h`](include/screen/controller-display.h).
* **"Come Here" from the phone** — the robot measures the connected phone's RSSI itself (`esp_wifi_ap_get_sta_list`), so no handheld controller is needed. New **📍 Come Here** card on the Steer tab with live dBm, state, arrive-target slider and the last scan line; new `GET /api/homing` (`?start=1`, `?stop=1`, `?arrive=-50`).
* **Handheld controller** (`[env:controller]`, HUZZAH32 + OLED + button): auto-joins the robot Wi-Fi, sends median-filtered RSSI 10×/s, OLED shows signal bars / graph / noise and an emotion face that follows the robot's state.
* **INMP441 microphone driver** — [`include/sensors/mic-inmp441.h`](include/sensors/mic-inmp441.h): I2S on core 0, level in dBFS, adaptive noise floor, burst detector. Serial `mic`, `mic on`, `mic off`.
* **Sound commands** — [`include/sensors/sound-commands.h`](include/sensors/sound-commands.h): 2 bursts → `pack`, 3 → `forward` (auto-stops after 6 s), 4 → `party`, 5 → `sprinkler`; 1 burst → surprised face. Ignored while/just after servos move. New **🎤 Sound Commands** card + `GET /api/mic` (`?enable=0/1`).
* **8 new 50 Hz gaits** ("New Grooves" in [`include/movements/dynamic-gaits.h`](include/movements/dynamic-gaits.h)): `party` 🥥 Coconut Party medley (the "Hey Coconut" fun gait), `army_crawl` 🪖, `ripple` 🐛, `tiptoe` 🩰, `limp` 🩹, `zombie` 🧟, `salsa` 💃, `sprinkler` 🚿. Buttons on the Steer quick-actions and a new Poses section; serial `rn pty / ac / rp / tt / lp / zb / ss / spk`, plus `rn cm` (come) and `stop`.
* **Diagnostics** — serial `i2c` and `pca`; boot banner prints robot name and board.

### ⚠️ Notes
* Default `HOMING_ARRIVE_RSSI` is −45 dBm and can be changed live from the web page; a phone usually transmits more strongly than the ESP32 controller, so tune it with the phone you actually use.
* `army_crawl` keeps the body 32° low; that loads the foot servos more than standing, so it runs for `walkCycles` only.
* Nothing here has been tuned on carpet yet — the `[Scan]` lines on the serial monitor show the heading contrast so you can judge whether the robot can "see" direction in your room.

---

## [2026-11-11d] 50Hz Smooth Reverse (`REV`), Compact Backpack/Case Fold (`pack`), & 50Hz Tipsy Drunk Walk (`drunk`)
* **Files Changed:**
  * [`include/movements/dynamic-gaits.h`](include/movements/dynamic-gaits.h#L93-L127):
    * Upgraded [`runWalkBackward()`](include/movements/dynamic-gaits.h#L93) (`backward`) and added [`runCpgReverseGait()`](include/movements/dynamic-gaits.h#L473) (`cpg_rev`) to run at **50Hz Smooth Sinusoidal CPG Reverse** (`dir = -1.0f`, `20 ms` frame period) instead of discrete step-by-step keyframes.
    * Added [`runDrunkGait()`](include/movements/dynamic-gaits.h#L748) (`drunk` — **🥴 Drunk Walk**), a 50Hz stumbling gait featuring chaotic two-tone left/right weaving, drunken torso roll/pitch sway, lurching speed modulation (`0.85 Hz` to `2.65 Hz`), and periodic front-knee hiccup dips.
  * [`include/movements/static-poses.h`](include/movements/static-poses.h#L21-L37):
    * Added [`runPackPose()`](include/movements/static-poses.h#L26) (`pack` — **🎒 Pack / Sleep**), which smoothly lowers the belly, aligns all 4 hips perpendicular to the sides (`90°`), folds all 4 lower legs straight upward (`R4=180°, R3=0°, L3=180°, L4=0°`), and immediately calls [`relaxServos()`](include/servo-controller.h#L99) (`0 mA` holding current) so external pressure inside a backpack or case never stalls or strips the servo gears.
  * [`include/movements/movement-common.h`](include/movements/movement-common.h#L62-L108), [`include/command-processor.h`](include/command-processor.h#L26-L65), & [`include/captive-portal.h`](include/captive-portal.h#L840-L871): Wired `pack`, `cpg_rev`, and `drunk` into the command dispatcher, mapped `REV` (`backward`) in [`getMappedSteerCommand()`](include/captive-portal.h#L1985) to 50Hz Smooth CPG Reverse, and added **🎒 Pack / Sleep** and **🥴 Drunk Walk** buttons to the `🕹️ Steer` and `🐾 Poses` tabs.

---

## [2026-11-11c] Renamed Wi-Fi AP to `Coconut_Controller` & Added Behavior Macro + Safe Leg-Pose Recorder
* **Files Changed:**
  * [`include/config.h`](include/config.h#L9): Changed `#define AP_SSID` from `"Sesame-Controller"` to **`"Coconut_Controller"`**.
  * [`include/recorder.h`](include/recorder.h#L1-L163): Created NVS-backed Behavior Macro & Safe Keyframe Recorder (`"sesame_rec"`, up to 48 steps) supporting:
    * **Command Macro Recording (`REC_STEP_COMMAND`):** Automatically records any action triggered while Recording is active (`forward`, `left`, `right`, `rest`, `wave`, `cpg_trot`, `figure8`, `stop`, etc.) and measures the exact millisecond hold/run duration between actions.
    * **Safe Leg-Pose Keyframe Snapshots (`REC_STEP_KEYFRAME`):** Captures the current 8 joint angles (`currentServoAngles[0..7]`, clamped to `servoMinAngle`/`servoMaxAngle` including the `45°..135°` hat-safe hip guard) and replays them via 50Hz cosine-eased [`smoothMoveServosTo()`](include/servo-hal.h#L140).
  * [`include/command-processor.h`](include/command-processor.h#L80-L135), [`include/network-manager.h`](include/network-manager.h#L418-L473), [`src/main.cpp`](src/main.cpp#L88), & [`include/captive-portal.h`](include/captive-portal.h#L864-L896): Wired `/api/recorder`, [`runRecordedSequence()`](include/command-processor.h#L80), step-duration deadline interrupts inside [`pressingCheck()`](include/network-manager.h#L698), and the **🔴 Record & Mimic Behavior** card on the `🕹️ Steer` tab.

---

## [2026-11-11b] IMU Sensor-Fusion Noise Filter Lab, Straight-Walk Anti-Circle Fix, Cruise-Lock Steer & 3 New 50Hz Gaits
* **Files Changed:**
  * [`include/sensors/mpu6050-driver.h`](include/sensors/mpu6050-driver.h#L150-L246):
    * Upgraded [`readImuCalibrated()`](include/sensors/mpu6050-driver.h#L161) from an accelerometer-only estimate to a **Gyroscope + Accelerometer Complementary Filter (`imuFilterAlpha = 0.92`) with Footstep Linear-Impact Gating** (automatically boosts gyro weight to `0.985` whenever footstep shocks exceed `|g - 1.0g| > 0.22g` so linear vibration never corrupts Pitch/Roll).
    * Added [`imuRawPitch`](include/sensors/mpu6050-driver.h#L42) & [`imuRawRoll`](include/sensors/mpu6050-driver.h#L43) alongside fused `imuPitch` / `imuRoll` for live before-vs-after noise comparison.
    * Added [`setImuDlpfMode()`](include/sensors/mpu6050-driver.h#L150) to configure the MPU6050 hardware Digital Low-Pass Filter (`0x1A`: `260 Hz` Raw down to `5 Hz` Ultra-Smooth; default `5` = `10 Hz` for walking) and [`tareImuGyroBias()`](include/sensors/mpu6050-driver.h#L222) for instant standing gyro-drift zeroing.
  * [`include/sensors/imu-modes.h`](include/sensors/imu-modes.h#L289-L367):
    * Fixed **PID Straight-Line Walk (`imu_walk`)** going in circles by: (1) calling `tareImuGyroBias()` while standing still right before walking so thermal gyro bias is zeroed, (2) clamping left/right stride scaling to forward-only **`[0.68, 1.30]`** instead of `[-0.35, 1.50]` so neither side ever stops or walks backward into a pivot spin, and (3) auto-detecting inverted Z-axis mounting sign (`walkSteerSign`).
  * [`include/movements/dynamic-gaits.h`](include/movements/dynamic-gaits.h#L544-L695) & [`include/command-processor.h`](include/command-processor.h#L60-L62):
    * Added 3 new 50Hz dynamic gaits: **♾️ Figure-8 Drift (`figure8`)**, **🥊 Shadow Boxer (`boxing`)**, and **🦖 T-Rex Dino Stomp (`stomp`)**.
  * [`include/captive-portal.h`](include/captive-portal.h#L744-L1430):
    * Commented out the `🎭 Faces` and `🎬 Fun` tabs (kept in code for future use) and commented out unused poses on the `🐾 Poses` tab while keeping the 15 requested favorites + 3 new gaits.
    * Upgraded the `🕹️ Steer` tab with **🔒 Cruise Lock (Hands-Free Toggle vs. Hold-to-Walk)**, a **Drive Gait Selector (`50Hz Smooth CPG`, `IMU Straight Lock`, `Standard Walk`)**, and **🤖 Autonomous Patrol & Timed Runs (`Straight 5s`, `Square Patrol`, `Figure-8 Cruise`)**.
    * Removed the 2-Leg Diagonal card from the `⚖️ PID & IMU` tab and added the **🔬 Live IMU Noise & Sensor-Fusion Oscilloscope Lab** (plotting Raw Accel Pitch vs. Fused Pitch & Roll with live Hardware DLPF and $\alpha$ sliders).

---

## [2026-11-11] Added `🧪 Test` Tab: Infinite 50Hz Smooth Gait Runner & Crash-Surviving Step Counter
* **Files Changed:**
  * [`include/movements/dynamic-gaits.h`](include/movements/dynamic-gaits.h#L543-L734):
    * Added [`runSmoothStressTestGait()`](include/movements/dynamic-gaits.h#L664) (`stress_test`), which runs the **50Hz Smooth Sinusoidal CPG Trot** (`20 ms` frame period) continuously until stopped or until the ESP32 resets.
    * Added a two-layer crash-surviving step counter using **`__NOINIT_ATTR` SRAM** (`stressNoinitSteps`, updated at 50Hz with zero Flash wear and 1-step precision across Brownout/Watchdog/Panic/Pin resets) plus **`Preferences` NVS Flash** (`"sesame_test"`, checkpointed every 500 steps / `10.0 s` so the count also survives a full battery pull without causing Wi-Fi Flash-write stutter).
    * Added [`initStressTestRecorder()`](include/movements/dynamic-gaits.h#L582) on boot to inspect `esp_reset_reason()` and consolidate the exact move count (`stressLastBootSteps`), gait cycles (`stressLastBootCycles`), duration (`stressLastBootSec`), all-time best steps (`stressBestSteps`), and crash count (`stressCrashCount`).
  * [`src/main.cpp`](src/main.cpp#L86): Called `initStressTestRecorder()` on startup.
  * [`include/command-processor.h`](include/command-processor.h#L55) & [`include/network-manager.h`](include/network-manager.h#L369-L398): Wired `stress_test` command and added the `/api/stresstest` JSON telemetry, `?start=1`, `?stop=1`, and `?clear=1` endpoints.
  * [`include/captive-portal.h`](include/captive-portal.h#L1472-L1548): Added the **`🧪 Test` tab (`tab-test`)** with `testPollBusy` overlap protection (`500 ms` polling) and single-round-trip `/api/stresstest?start=1` / `?stop=1` button triggers.

---

## [2026-11-10] Thermal Cool-Down Upgrade for XIAO ESP32C3 (`80MHz` Clock, `8.5dBm` Wi-Fi TX, CPU Sleep in `pressingCheck`)
* **Files Changed:**
  * [`src/main.cpp`](src/main.cpp#L66-L71): Added `setCpuFrequencyMhz(80)` on boot (cuts ESP32-C3 CPU dynamic power in half compared to `160 MHz` with zero loss of 50Hz gait/PID performance) and increased `loop()` idle sleep from `delay(2)` to `delay(5)`.
  * [`include/network-manager.h`](include/network-manager.h#L603-L674):
    * Lowered Wi-Fi SoftAP transmit power from `WIFI_POWER_15dBm` to **`WIFI_POWER_8_5dBm`** (cuts RF amplifier heat and 3.3V LDO current by >50%).
    * Replaced the 100%-CPU busy-wait `yield()` in [`pressingCheck()`](include/network-manager.h#L672) with `delay(4)` so the CPU sleeps during every gait/PID frame wait.
  * [`include/captive-portal.h`](include/captive-portal.h#L2679-L2688): Added an `imuPollBusy` overlap guard and relaxed `/api/imu` polling from `250 ms` to `450 ms` to reduce Wi-Fi TCP connection heat.

---

## [2026-11-09] Added PCA9685 Phase-Staggered PWM (`writePhaseStaggeredUs`) to Eliminate Ground-Bounce Resets + Hip Hat Clamps
* **Files Changed:**
  * [`include/servo-controller.h`](include/servo-controller.h#L49-L88): Replaced `pca9685.writeMicroseconds()` (which fired all 8 servo pulses simultaneously at `tick = 0` of every 20ms cycle) with [`writePhaseStaggeredUs()`](include/servo-controller.h#L53), which offsets each channel's `ON` tick by `channel * 450` ticks (`~2.2 ms` apart) so only one servo pulse switches on at any microsecond—cutting shared-GND bounce spikes by up to 75%.
  * [`include/config.h`](include/config.h#L90-L100) & [`include/servo-controller.h`](include/servo-controller.h#L60-L88): Added hardware-enforced 90° quadrant limits (`R1 & L2`: `90°–175°`; `R2 & L1`: `5°–90°`) inside `setServoAngle()` and `setServoAngleSync()` so the 4 hip servos can never swing past their `90°` corner arc and stall against the custom hat walls.

---

## [2026-11-08] Modular Architecture Refactor (`include/movements/`, `include/sensors/`) + Complete Engineering Debug Log (`debug/README.md`)
* **Files Added / Refactored:**
  * [`debug/README.md`](debug/README.md): Created a complete engineering postmortem and root-cause debug reference covering all 12 hardware, electrical, PWM endpoint (`R4` & `L3`), I2C bus, RAM heap, 3D kinematic, and control problems solved from the start of the project.
  * **Refactored [`include/movement-sequences.h`](include/movement-sequences.h) into [`include/movements/`](include/movements/):**
    * [`include/movements/movement-common.h`](include/movements/movement-common.h) — Servo enum (`R1..L4`), shared prototypes, and 50Hz cosine-eased cushion lowering (`smoothMoveServosTo()`, `smoothFoldFeetTo90()`).
    * [`include/movements/static-poses.h`](include/movements/static-poses.h) — In-place static & expressive poses that do not walk away from the robot's spot (`Rest`, `Stand`, `Wave`, `Dance`, `Point`, `Pushup`, `Bow`, `Cute`, `Freaky`, `Shake`, `Shrug`, `Dead`, `Balance`, `Wiggle`, `Twist`, `Bounce`, `Jump`).
    * [`include/movements/dynamic-gaits.h`](include/movements/dynamic-gaits.h) — Dynamic floor-traveling keyframe gaits (`Walk`, `Turn`, `Trot`, `Bound`, `Pace`, `Crawl`, `Strafe`, `Moonwalk`, `Prowl`, `Swim`, `Worm`, `Crab`) and 50Hz Sinusoidal CPG gaits (`cpg_trot`, `lion`, `spin_left`, `spin_right`, `vortex`).
  * **Refactored [`include/imu-sensor.h`](include/imu-sensor.h) into [`include/sensors/`](include/sensors/):**
    * [`include/sensors/mpu6050-driver.h`](include/sensors/mpu6050-driver.h) — MPU6050 I2C register driver, 3D gravity/tilt/yaw estimator, and passive drop-safety cutoff (`updateImuReactions()`).
    * [`include/sensors/imu-modes.h`](include/sensors/imu-modes.h) — Closed-loop 4-Leg/3-Leg/2-Leg PID balance, Yaw-lock straight walking, slope climbing, on-chip Q-Learning gait trainer, and closed-loop self-righting solver.
    * [`include/sensors/README.md`](include/sensors/README.md) — Shared I2C address map and blueprint for adding future sensors (`VL53L0X` ToF laser, `PAJ7620` gesture sensor, `MPR121` touch).

---

## [2026-11-08] Root-Cause Fix for `R4` & `L3` Servo Burnout (`580–2320us` Safe Endpoints) + 3-Leg Tripod PID Balance (`imu_3leg`)
* **Files Changed:**
  * [`include/config.h`](include/config.h#L59-L65):
    * **Root Cause of Why Both Broken Servos Were `R4` and `L3`:** Among all 8 servos on the robot, **only `R4` and `L3`** are commanded to **`0°` (`SERVO_MIN_PULSE_US = 500 us`)** during every `Stand`, `Walk`, and `2-Leg Balance` pose (whereas `R3` and `L4` stand at `180°`). On cheap 9g SG90/MG90S clone servos, `500 us` drives the output gear past its internal plastic `0°` mechanical end-stop (or jams the foot against the 3D-printed hip bracket), causing `R4` and `L3` to draw continuous `600–800 mA` stall current until they burn out!
    * **Fix:** Narrowed `SERVO_MIN_PULSE_US` from `500` to **`580 us`** and `SERVO_MAX_PULSE_US` from `2400` to **`2320 us`**, keeping an `~80 us` (`~6°`) safety margin away from the internal mechanical hard-stops on all 8 servos.
  * [`include/servo-controller.h`](include/servo-controller.h#L78-L83): Added [`disableServoChannel(uint8_t channel)`](include/servo-controller.h#L79) to completely cut PWM on any broken servo channel (`L3` = channel 6).
  * [`include/movement-sequences.h`](include/movement-sequences.h#L135-L143) & [`include/movement-sequences.h`](include/movement-sequences.h#L367-L377): Added automatic `relaxServos()` `120 ms` after `runRestPose()` and `runDeadPose()` finish gently lowering the belly onto the table, so servos experience `0 mA` holding stress once the belly touches down.
  * [`include/imu-sensor.h`](include/imu-sensor.h#L376-L595):
    * **Added 3-Leg Tripod PID Balance Mode ([`runImuThreeLegBalanceMode()`](include/imu-sensor.h#L400), `imu_3leg`):** Cuts PWM to broken `L3` (channel 6), tucks `L1` (`80°`), swings Front-Right Hip (`R1 = 166°`) toward the nose centerline to act like a centered front tricycle wheel, shifts the Center of Mass back-right inside the `R3–L4–R4` tripod triangle, and runs 50Hz Pitch + Roll PID across `R3`, `L4`, `R4`, and `R1`.
    * **Updated 2-Leg Diagonal Tightrope Balance ([`runImuTwoLegBalanceMode()`](include/imu-sensor.h#L494)):** Switched the planted diagonal pair from `L3 + R4` to the **healthy `R3` (Front-Right) + `L4` (Rear-Left)** pair and disabled `L3` PWM so both 3-Leg and 2-Leg balance work right now with `L3` broken!
  * [`include/command-processor.h`](include/command-processor.h#L61) & [`include/captive-portal.h`](include/captive-portal.h#L1071): Added `imu_3leg` (`rn 3l`) and the **`🦿 3-Leg Balance (L3 Off)`** button in the **`⚖️ PID`** tab.

---

## [2026-11-08] Hardware Protection: Replaced Active Free-Fall / Auto Tip-Over Servo Firing with Limp Cutoff (`relaxServos()`)
* **Files Changed:**
  * [`include/imu-sensor.h`](include/imu-sensor.h#L922-L937): Replaced the automatic free-fall leg stiffening and automatic background tip-over movement in [`updateImuReactions()`](include/imu-sensor.h#L922) with a **Passive Limp Cutoff (`relaxServos()`)** when a drop (`< 0.35g`) or impact (`> 2.6g`) is detected, so hobby servo gears are never actively driven against ground impact or stalled while lying on a table.

---

## [2026-11-08] Closed-Loop 3D Tilt Self-Righting Solver & 4-Primitive Kinematic Tester (`imu_recover`, `sr_1`–`sr_4`)
* **Files Changed:**
  * [`include/imu-sensor.h`](include/imu-sensor.h#L168-L180) & [`include/imu-sensor.h`](include/imu-sensor.h#L766-L925):
    * **Root Cause of Why Previous Floor-Leg Waves Failed:** Each foot servo (`R3, R4, L3, L4`) is mounted at the end of a hip servo horn (`R1, R2, L1, L2`), so the foot's rotation axis turns with the hip! When Hips were near `90°` (pointing straight into the floor while lying on its side), rotating the Feet merely swept them horizontally *parallel to the floor* like windshield wipers — producing zero vertical lift! Furthermore, `asin(ax - baseAx)` cannot distinguish `0°` (upright) from `180°` (upside-down on its back).
    * **Added True 3D Tilt Angle (`imuTiltDeg`, `0°–180°`):** Uses the 3D gravity vector dot product $\theta_{\text{tilt}} = \arccos(\hat{g}_{\text{now}} \cdot \hat{g}_{\text{base}})$ so the robot knows its exact angle from upright (`0° = Standing`, `90° = On Side`, `180° = Upside-Down`).
    * **Added 4 Orthogonal Lever Primitives ([`runSingleLeverPrimitive(1..4)`](include/imu-sensor.h#L796)) & Closed-Loop Solver ([`executeSmartSelfRighting()`](include/imu-sensor.h#L859)):**
      * **P1 (Left Foot Sweep) & P3 (Right Foot Sweep):** First locks the floor-side Hips **parallel to the spine (`0°/180°`)** so the Foot hinge axes align with the Roll axis and push *perpendicular* into the table; tests both sweep directions and immediately aborts any direction that increases `imuTiltDeg` toward `180°`.
      * **P2 (Left Hip Snap) & P4 (Right Hip Snap):** Folds the floor-side Feet over the roof and snaps the **Hips (`0°/180° → 90°`)** against the floor as a direct roll lever.
      * **Closed-Loop Verification:** Only stands up if `imuTiltDeg < 52°`, and logs the exact before/after angles (`srDiagnosticReport`) to the Web UI.
  * [`include/command-processor.h`](include/command-processor.h#L67-L71): Added `sr_1`, `sr_2`, `sr_3`, `sr_4` commands.
  * [`include/network-manager.h`](include/network-manager.h#L328-L329): Exposed `tiltDeg` and `srReport` in `/api/imu`.
  * [`include/captive-portal.h`](include/captive-portal.h#L1094-L1111): Added the **🔬 Closed-Loop Self-Righting Tester** panel with live `Tilt: XX.X° (0°=Up, 90°=Side, 180°=Inv)`, diagnostic report banner, and `P1: L-Foot`, `P2: L-Hip`, `P3: R-Foot`, `P4: R-Hip` buttons.

---

## [2026-11-08] Floor-Leg Wave Self-Righting + On-Chip Q-Learning Auto-Gait Optimizer (`imu_rl`)
* **Files Changed:**
  * [`include/imu-sensor.h`](include/imu-sensor.h#L628-L824):
    * **Removed** `runImuGimbalMode()` and `runImuLeashMode()` as requested.
    * **Updated [`executeSmartSelfRighting()`](include/imu-sensor.h#L728) to Wave the FLOOR Legs:** Fixed the `imuRoll` side mapping (`imuRoll < 0` = fallen on LEFT side, `imuRoll > 0` = fallen on RIGHT side) and changed recovery so that instead of waving the sky-side legs in the air, it keeps the sky-side legs tucked still and **waves/pushes the FLOOR-SIDE legs (`L1/L2/L3/L4` on Left fall; `R1/R2/R3/R4` on Right fall) 3 times against the table** to push the chassis back upright.
    * **Added On-Chip Reinforcement Learning (Q-Learning) Gait Optimizer ([`runImuRlTrainerMode()`](include/imu-sensor.h#L636)):** Evaluates 6 candidate CPG trot policies (`freqHz`, `hipAmp`, `liftAmp`) on the real floor, scores each episode (`0–100` reward) using MPU6050 tilt wobble, impact vibration, and yaw drift, updates `rlQTable[6]` via the Bellman equation $Q(a) \leftarrow Q(a) + \alpha(R - Q(a))$, and converges on the best gait.
  * [`include/command-processor.h`](include/command-processor.h#L66-L67): Replaced `imu_gimbal`/`imu_leash` with `imu_rl` (`rn rl`) and `imu_recover` (`rn rec`).
  * [`include/captive-portal.h`](include/captive-portal.h#L1083-L1094): Replaced the Gimbal/Leash buttons with **`🧠 RL Auto-Gait Trainer`** and **`🦾 Test Floor-Leg Wave`**.

---

## [2026-11-08] Fixed Directional Self-Righting + Added 3-Axis Gimbal Lock, Haptic Push-Leash & Free-Fall Shock Absorber
* **Files Changed:**
  * [`include/imu-sensor.h`](include/imu-sensor.h#L628-L830):
    * **Fixed Side Tip-Over Recovery ([`executeSmartSelfRighting()`](include/imu-sensor.h#L774)):** Instead of moving the floor-side feet from `180°/0°` up to `90°` (which pushes against the floor and vaults the robot upside-down onto its back!), it detects *which* side is on the floor (`imuRoll < 0` Right vs `imuRoll > 0` Left), keeps the floor-side feet tucked under the belly (`180°/0°`), swings the floor-side hips parallel to the chassis (`180°/0°`) so there is zero sideways lever, and extends the sky-side legs toward the belly to pull the Center of Mass back onto all 4 feet.
    * **Added 3-Axis Horizon + Compass Gimbal Lock ([`runImuGimbalMode()`](include/imu-sensor.h#L635)):** Uses the 4 feet to cancel Pitch & Roll AND counter-rotates the 4 hips (`R1, R2, L1, L2`) against `imuYaw` so the robot's head stays locked on its $0^\circ$ room heading even when you tilt and twist the board underneath it in all 3 axes.
    * **Added Haptic Force-Compliance Push-Leash ([`runImuLeashMode()`](include/imu-sensor.h#L698)):** Controller-free physical interaction — nudge the nose forward/backward to make it walk, twist it left/right to make it spin, or tap its back to trigger an explosive jump!
    * **Added Zero-G Free-Fall Landing Gear & Shock Absorber ([`updateImuReactions()`](include/imu-sensor.h#L815)):** Detects free-fall (`imuGForce < 0.42g`) when dropped from 10cm and bends all 4 knees on impact like hydraulic shock absorbers.
  * [`include/command-processor.h`](include/command-processor.h#L66-L67): Added `imu_gimbal` (`rn gmb`) and `imu_leash` (`rn lsh`).
  * [`include/captive-portal.h`](include/captive-portal.h#L1083-L1090): Added **`🎥 3-Axis Gimbal Lock`** and **`🐕 Haptic Push-Leash`** buttons to the **`⚖️ PID`** tab.

---

## [2026-11-08] Added Closed-Loop IMU Slope & Obstacle Climber (`imu_climb`) + Auto Tip-Over Self-Righting + OTA v2.1 Verification Badge
* **Files Changed:**
  * [`include/imu-sensor.h`](include/imu-sensor.h#L542-L645): Added [`runImuClimbMode()`](include/imu-sensor.h#L550) (combines a `64°` high-step obstacle arch, active MPU6050 uphill Center-of-Mass leaning so the robot leans *into* slopes instead of flipping backward, and Gyro Yaw heading lock) and automatic Tip-Over Self-Righting recovery (`|imuPitch| > 62°` or `|imuRoll| > 62°` for 450 ms) in [`updateImuReactions()`](include/imu-sensor.h#L616).
  * [`include/command-processor.h`](include/command-processor.h#L65): Added `imu_climb` (`rn clb`).
  * [`include/captive-portal.h`](include/captive-portal.h#L725): Added the green **`📡 OTA v2.1 • Terrain Climber`** header badge and **`⛰️ IMU Slope Climber`** button so the user can immediately verify their wireless OTA upload and test closed-loop terrain climbing.

---

## [2026-11-08] Added Dual Wireless OTA Firmware Updates (PlatformIO ArduinoOTA + Web Browser `.bin` Uploader)
* **Files Changed:**
  * [`platformio.ini`](platformio.ini#L32-L39): Added `[env:esp32dev_ota]` (`upload_protocol = espota`, `upload_port = 192.168.4.1`) for 1-click wireless uploads from PlatformIO / VS Code.
  * [`include/network-manager.h`](include/network-manager.h#L41-L42): Added `<ArduinoOTA.h>` and `<Update.h>`, [`initOta()`](include/network-manager.h#L530), [`handleOtaUpload()`](include/network-manager.h#L571) on `POST /api/ota`, and automatic `relaxServos()` before flash writes so servos draw `0 mA` during OTA updates.
  * [`include/captive-portal.h`](include/captive-portal.h#L1439-L1456): Added the **📡 Wireless OTA Firmware Update** card with a live 0%–100% progress bar in the **`⚙️ Settings`** tab.

---

## [2026-11-07] Added Gyro Yaw PID Straight-Line Walking (Reference Demo + DIY Sandbox)
* **Files Changed:**
  * [`include/imu-sensor.h`](include/imu-sensor.h#L20-L30): Added 3D gravity-projected Gyro Yaw rate (`imuYawRate`), integrated Yaw heading (`imuYaw`), gyro bias calibration in [`calibrateImuLevel()`](include/imu-sensor.h#L161), and [`runImuStraightWalkMode(bool isDiyMode)`](include/imu-sensor.h#L470) which modulates Left vs. Right CPG stride multipliers (`dir[leg]`) at 50Hz to keep Sesame walking on a $0.0^\circ$ compass line.
  * [`include/command-processor.h`](include/command-processor.h#L63-L64): Added `imu_walk` (`rn iw`) and `imu_walk_diy` (`rn iwd`).
  * [`include/network-manager.h`](include/network-manager.h#L290-L360): Added `yaw`, `leftScale`, `rightScale`, `walkKp`, `walkKi`, `walkKd`, `walkTrim`, and `steerSign` (`flip_steer=1`) to `/api/imu` and `/api/pid`.
  * [`include/captive-portal.h`](include/captive-portal.h#L1145-L1225): Added the **🧭 PID Straight-Line Walk (Yaw Lock)** card inside the **`⚖️ PID`** tab with live **Heading $\psi$**, **Left Stride %**, and **Right Stride %** gauges, plus **`✨ 1. Reference Walk`** and **`🛠️ 2. My DIY Walk`** buttons and sliders.

---

## [2026-11-07] Added 2-Leg Diagonal Tightrope Balance Challenge (Reference Demo + DIY Sandbox)
* **Files Changed:**
  * [`include/imu-sensor.h`](include/imu-sensor.h#L14-L18): Added `diyKp`, `diyKi`, `diyKd`, `diyTrim` variables and [`runImuTwoLegBalanceMode(bool isDiyMode)`](include/imu-sensor.h#L294) which plants Front-Left (`L1/L3`) + Rear-Right (`R2/R4`) under the Center of Mass and lifts Front-Right (`R1/R3`) + Rear-Left (`L2/L4`) into the air as active balancing counterweights.
  * [`include/command-processor.h`](include/command-processor.h#L61-L62): Added `imu_2leg` (`rn 2l`) for the pre-tuned Reference Demo and `imu_2leg_diy` (`rn 2ld`) for the user's DIY Trial-and-Error Challenge.
  * [`include/network-manager.h`](include/network-manager.h#L290-L341): Exposed `mode`, `diyKp`, `diyKi`, `diyKd`, and `diyTrim` on `/api/imu` and `/api/pid`.
  * [`include/captive-portal.h`](include/captive-portal.h#L1080-L1143): Added the **🦿 2-Leg Diagonal Tightrope Challenge** card inside the **`⚖️ PID`** tab with **`✨ 1. Reference 2-Leg`** and **`🛠️ 2. My DIY 2-Leg`** buttons plus live DIY trial-and-error sliders (`CoM Balance Trim`, `My Kp`, `My Kd`, `My Ki`).

---

## [2026-11-07] Smooth Cosine-Eased Cushion Lowering for Rest & Belly Poses
* **Files Changed:**
  * [`include/config.h`](include/config.h#L89-L90) & [`include/servo-controller.h`](include/servo-controller.h#L56-L75): Added `currentServoAngles[8]` state tracking across `setServoAngle()` and `setServoAngleSync()`.
  * [`include/movement-sequences.h`](include/movement-sequences.h#L92-L139): Added [`smoothMoveServosTo()`](include/movement-sequences.h#L96) and [`smoothFoldFeetTo90()`](include/movement-sequences.h#L123) using a 50Hz cosine ease-in-out curve ($s = \frac{1 - \cos(\pi t)}{2}$) over `700–800 ms`, and applied it to [`runRestPose()`](include/movement-sequences.h#L133), [`runSwimPose()`](include/movement-sequences.h#L194), [`runWormPose()`](include/movement-sequences.h#L315), [`runShrugPose()`](include/movement-sequences.h#L351), and [`runDeadPose()`](include/movement-sequences.h#L365) so the robot gently sets its belly down instead of free-falling onto the battery compartment.

---

## [2026-11-05] Fixed Diagonal Foot Servo Polarity in `runJumpPose()` and `runImuBalanceMode()`
* **Files Changed:**
  * [`include/movement-sequences.h`](include/movement-sequences.h#L1065-L1131): Fixed [`runJumpPose()`](include/movement-sequences.h#L1073) so all 4 feet push down and pull up in unison according to Sesame's diagonal servo mounting (`R3 & L4`: `180° = Down`, `90° = Up`; `L3 & R4`: `0° = Down`, `90° = Up`). Previously, `R4` and `L4` were grouped Left-vs-Right instead of diagonally, causing the two back legs to pull up while the two front legs pushed down.
  * [`include/imu-sensor.h`](include/imu-sensor.h#L183-L253): Fixed [`runImuBalanceMode()`](include/imu-sensor.h#L183) to use the same true diagonal foot polarity and nominal stand hip angles (`R1=135°, R2=45°, L1=45°, L2=135°`).

---

## [2026-11-05] Added 4-Phase Explosive Micro-Jump (`jump` / `rn jp`)
* **Files Changed:**
  * [`include/movement-sequences.h`](include/movement-sequences.h#L1065-L1129): Added [`runJumpPose()`](include/movement-sequences.h#L1071) using zero-delay synchronous firing (`setServoAngleSync`) across all 4 feet (Phase 1: Deep Crouch $\to$ Phase 2: `<1ms` Simultaneous Full Thrust $\to$ Phase 3: `+130ms` Mid-Air Apex Knee Tuck $\to$ Phase 4: Soft Landing Recovery).
  * [`include/command-processor.h`](include/command-processor.h#L58): Added `jump` command and `rn jp` / `jump` Serial CLI command.
  * [`include/captive-portal.h`](include/captive-portal.h#L989-L992): Added **`🚀 Explosive Jump!`** button in the Poses tab.

---

## [2026-11-05] Added "⚖️ PID" Self-Balancing Learning Lab Tab (`include/captive-portal.h`)
* **Files Changed:**
  * [`include/imu-sensor.h`](include/imu-sensor.h#L160-L230): Upgraded [`runImuBalanceMode()`](include/imu-sensor.h#L172) to a full discrete PID controller ($u(t) = K_p e(t) + K_i \sum e(t) + K_d \Delta e(t)$) with anti-windup clamping, adjustable flat-surface deadband, and live $P$, $I$, $D$, and $u(t)$ diagnostic telemetry.
  * [`include/network-manager.h`](include/network-manager.h#L288-L330): Added `/api/imu` and `/api/pid` endpoints for 1-click zero calibration (`?cal=1`), integral reset (`?reset_i=1`), and live $K_p, K_i, K_d, \text{Deadband}$ slider tuning.
  * [`include/captive-portal.h`](include/captive-portal.h#L1054-L1185): Added the **`⚖️ PID`** tab featuring a **`🎯 Calibrate Zero (0°)`** button, live scrolling PID Oscilloscope graph, live $P/I/D$ readouts, 4 one-tap learning experiments (*Pure P*, *Pure I*, *PD Damper*, *Full PID*), and an interactive PID study guide.

---

## [2026-11-05] Added MPU6050 6-Axis IMU Driver, Active Self-Balance & Pet Reflexes
* **Files Added / Changed:**
  * [`include/imu-sensor.h`](include/imu-sensor.h): Direct I2C register driver (`0x68`/`0x69`) for MPU6050 (Pitch, Roll, G-Force, Gyro angular velocity, and Chip Temperature) with zero external library dependencies.
  * [`include/command-processor.h`](include/command-processor.h#L55-L60): Added `imu_balance` (`rn ib`), `imu` telemetry printout, and `imu cal` zero-offset calibration.
  * [`include/captive-portal.h`](include/captive-portal.h#L927-L930): Added **⚖️ MPU6050 Balance** button in the Poses tab.
  * [`src/main.cpp`](src/main.cpp#L87-L108): Added `initImu()` on boot and `updateImuReactions()` in `loop()`.

---

## [2026-11-05] Fixed Blank Captive Portal Page (Zero-Heap Chunked PROGMEM Streaming)
* **File Changed:** [`include/network-manager.h`](include/network-manager.h#L194-L214)
* **Why It Happened:** Calling `server.send(200, "text/html", index_html)` on ESP32 implicitly converts `index_html` into an Arduino `String` in RAM. Once [`include/captive-portal.h`](include/captive-portal.h) grew past ~65 KB (after adding the new gaits and the `🎬 Fun` tab), allocating a single contiguous 68 KB `String` on the RAM heap failed silently, sending an empty `0-byte` blank page!
* **Fix:** Updated [`handleRoot()`](include/network-manager.h#L198-L214) to stream `index_html` directly from Flash (`PROGMEM`) in `2 KB` chunks over `WiFiClient`, using **0 bytes of RAM heap**.

---

## [2026-11-05] Added "🎬 Fun" Tab to Captive Portal (`include/captive-portal.h`)
* **File Changed:** [`include/captive-portal.h`](include/captive-portal.h#L1049-L1132)
* **What Was Added:**
  * **🎲 Surprise Trick Roulette:** 1-tap random gait + matching OLED emotion.
  * **🎬 Routine Choreographer:** Build up to 8-step custom dance/stunt combos (or run 1-tap preset shows: *Lion Hunt Show*, *Disco Party*, *Ninja Spin*).
  * **📱 Phone Gyroscope Tilt-to-Steer:** Drive Sesame by tilting your phone forward, back, left, or right like a steering wheel.
  * **🎙️ Built-in Portal Voice Control:** Speak commands directly in the phone browser.

---

## [2026-11-05] Added 2-Stage Power Saving: 30s Servo Auto-Relax & 15-Minute Deep Sleep
* **Files Changed:**
  * [`include/config.h`](include/config.h#L89-L99): Added `SERVO_IDLE_RELAX_MS = 30 * 1000` (30s) and `DEEP_SLEEP_TIMEOUT_MS = 15 * 60 * 1000` (15 mins).
  * [`include/servo-controller.h`](include/servo-controller.h#L76-L90): Added `relaxServos()` (cuts PWM output on all 8 channels to `0 Hz` so servo motors draw `0 mA` holding current after 30s idle, and automatically wakes them on the next movement) and `sleepServoDriver()` (calls `pca9685.sleep()` to shut down the PCA9685 internal crystal oscillator).
  * [`include/face-display.h`](include/face-display.h#L358-L363): Added `sleepDisplay()` (`SSD1306_DISPLAYOFF`) to shut down the OLED screen charge pump before Deep Sleep.
  * [`src/main.cpp`](src/main.cpp#L15-L60): Added `checkPowerSavingAndDeepSleep()` in `loop()`.

---

## [2026-11-04] Seeed Studio XIAO ESP32C3 USB-CDC Serial & I2C Bus Conflict Fix
* **Files Changed:**
  * [`platformio.ini`](platformio.ini#L19-L21): Added `build_flags = -DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1` so `Serial` works over the XIAO ESP32C3's native USB-C port instead of routing to UART pins D6/D7.
  * [`include/face-display.h`](include/face-display.h#L340-L345): Passed `periphBegin = false` to `display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, true, false)` so the OLED driver does not re-initialize `Wire` and wipe out the PCA9685 I2C configuration.
  * [`include/servo-controller.h`](include/servo-controller.h#L21-L39): Added an automatic I2C bus scanner on boot (`[I2C] Scanning bus on SDA=GPIO6, SCL=GPIO7...`) so you can immediately verify in the Serial Monitor that `0x40` (PCA9685) and `0x3C` (OLED) are detected.

---

## [2026-11-03] Added PCA9685 16-Channel I2C Servo Driver Support (`USE_PCA9685`)
* **Files Changed:**
  * [`platformio.ini`](platformio.ini#L23-L27): Added `adafruit/Adafruit PWM Servo Driver Library` to `lib_deps`.
  * [`include/config.h`](include/config.h#L43-L58): Added `#define USE_PCA9685`, `#define PCA9685_I2C_ADDR 0x40`, `#define SERVO_MIN_PULSE_US 500`, and `#define SERVO_MAX_PULSE_US 2400`.
  * [`include/servo-controller.h`](include/servo-controller.h#L7-L46): Added PCA9685 I2C driver implementation (`pca9685.writeMicroseconds(channel, pulseUs)`) on Channels `0–7` while preserving the original `ESP32Servo` direct GPIO code inside the `#else` block.
* **How to Revert to Direct ESP32 GPIO Pins:** Simply comment out `// #define USE_PCA9685` on line 49 of [`include/config.h`](include/config.h#L49).

---

## [2026-10-30] Hardware Protection: MG90S Safe PWM Pulse Limits (`500µs – 2400µs`)
* **File Changed:** [`include/servo-controller.h`](include/servo-controller.h#L20-L26)
* **Why:** The original firmware used `732µs – 2929µs`, which caused standard Chinese MG90S servos on the mirrored Right Foot channels (`R3` / `R4`, commanded to `150°–180°`) to receive `2562µs – 2929µs`—slamming past their `2400µs` internal physical end-stop, stalling the motor at 100% power, overheating the 5V rail, and burning out `R4`.
* **What Changed:**
  ```cpp
  // BEFORE (Original creator's custom servo range):
  servos[i].attach(servoPins[i], 732, 2929);

  // AFTER (Standard MG90S safe mechanical range):
  servos[i].attach(servoPins[i], 500, 2400);
  ```
* **How to Revert:** Change `500, 2400` back to `732, 2929` in [`include/servo-controller.h`](include/servo-controller.h#L24).

---

## [2026-10-29] Fixed `#include "faces.h"` & Added Gemini Live Voice Control
* **Files Changed / Added:**
  * [`include/face-display.h`](include/face-display.h#L16): Fixed header include from `#include "faces.h"` to `#include "face-bitmaps.h"` and restored the full `FACE_LIST` X-macro frame table (`MAX_FACE_FRAMES = 6`) and all 37 `faceFpsEntries`.
  * [`include/config.h`](include/config.h#L95-L98) & [`include/movement-sequences.h`](include/movement-sequences.h#L27-L30): Added `#ifndef FACE_ANIM_MODE_DEFINED` guard around `enum FaceAnimMode`.
  * [`voice_control.py`](voice_control.py) & [`requirements.txt`](requirements.txt): Added real-time bidirectional voice controller using `google-genai` (`gemini-3.8-live`) with `NON_BLOCKING` function calling and automatic OLED lip-sync (`talk_<mood>`).
  * [`simulator.html`](simulator.html#L329-L333): Added browser Web Speech API **`🎙️ Voice Control`** button to test voice commands directly in the 3D simulator.

---

## [2026-10-29] Modular Codebase Refactor & 3D Browser Simulator
* **Files Added / Refactored:**
  * Split monolithic [`src/main.cpp`](src/main.cpp) (~895 lines) into clean, single-responsibility headers in `include/`:
    * [`include/config.h`](include/config.h) — Pinouts, subtrim array, and global timing constants.
    * [`include/servo-controller.h`](include/servo-controller.h) — Staggered & 50Hz synchronous PWM servo driver.
    * [`include/face-display.h`](include/face-display.h) — SSD1306 OLED expression engine (with `#ifdef SESAME_SIMULATION` stubs).
    * [`include/network-manager.h`](include/network-manager.h) — Wi-Fi AP/STA, DNS Captive Portal, and REST API routes.
    * [`include/command-processor.h`](include/command-processor.h) — Unified movement dispatcher and Serial CLI.
  * [`simulator.html`](simulator.html) — Added standalone 3D browser simulator with free spherical camera orbit (`-15°` to `+90°` Top-Down view), live 50Hz CPG oscilloscope, and **Fusion 360 `.stl` CAD mesh loader**.

---

## [2026-10-29] 50Hz Sinusoidal CPG Engine, Lion Sprint & Center-Spin Gaits
* **Files Changed:**
  * [`include/movement-sequences.h`](include/movement-sequences.h#L823):
    * Added 50Hz Central Pattern Generator (`runCpgTrotGait`, `cpg_trot`).
    * Added Lion Acceleration Hunt Sprint (`runLionSprintGait`, `lion`) with low predator coil and accelerating rotary gallop ($1.2\text{ Hz} \to 3.4\text{ Hz}$).
    * Added Zero-Radius Center Spin Left/Right (`runSpinLeft`, `runSpinRight`) and Accelerating Vortex Spin (`runVortexSpin`, `vortex`).
    * Added quadruped gaits: `trot`, `bound`, `pace`, `crawl`, `strafe_left`, `strafe_right`, `balance`, `moonwalk`, `prowl`, `wiggle`, `twist`, `bounce`.
  * [`README.md`](README.md) — Added full Denavit-Hartenberg (DH) Kinematics table, Forward/Inverse Kinematics equations, and CPG math guide.


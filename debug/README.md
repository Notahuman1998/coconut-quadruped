# Debug log: what broke and how we fixed it

Every hardware, electrical, firmware and math problem we hit while building the robot (called Sesame in the older notes), with the cause and the fix. The table is the short version. Longer explanations of the harder ones are below it.

## All 13 problems

| # | What went wrong | Area | Cause | Fix |
| :- | :--- | :--- | :--- | :--- |
| 1 | Servos `R4` (first) and `L3` (second) stopped working | Electrical / PWM | The original firmware used `732–2929 µs`, later `500–2400 µs`. Only `R4` and `L3` stand at `0°` (`500 µs`), which pushes cheap 9g `SG90/MG90S` gears past their internal plastic stop, so the motor stalls at `700 mA` the whole time | Pulse limits narrowed to `580–2320 µs` in [`include/config.h`](../include/config.h), `relaxServos()` after Rest and Dead, and a 3-leg balance mode (`imu_3leg`) with the `L3` PWM off |
| 2 | The XIAO ESP32C3 printed nothing to the serial monitor, and the OLED broke the PCA9685 | Board / I2C | The ESP32C3 uses native USB-CDC and needs `ARDUINO_USB_CDC_ON_BOOT=1`. `Adafruit_SSD1306::begin()` also restarted `Wire` on the default ESP32 pins (`21/22`), which wiped out the PCA9685 bus on `GPIO6/GPIO7` | USB-CDC flags in [`platformio.ini`](../platformio.ini), auto-detected `SDA=6, SCL=7`, and `periphBegin = false` for `display.begin()` in [`include/screen/face-display.h`](../include/screen/face-display.h) |
| 3 | The build failed on `#include "faces.h"`, and OLED animations were missing | Firmware build | The original repo had renamed `faces.h` to `face-bitmaps.h` and declared `enum FaceAnimMode` twice | Changed the include to `#include "face-bitmaps.h"` and added `#ifndef FACE_ANIM_MODE_DEFINED` guards |
| 4 | The control page (`192.168.4.1`) suddenly loaded completely white | ESP32 memory | `server.send(200, "text/html", index_html)` copied the `>65 KB` `PROGMEM` page into one `String` on the heap. That failed silently and sent `0 bytes` | The page is now sent straight from flash in `2 KB` chunks, in [`include/network-manager.h`](../include/network-manager.h) |
| 5 | In the jump and the 4-leg balance, the back legs twisted the opposite way to the front legs | Joint direction | The 4 foot servos are mounted diagonally: on `R3` and `L4`, `180°` is down, and on `L3` and `R4`, `0°` is down. We had grouped them as right (`R3/R4`) and left (`L3/L4`), so the rear legs pulled up while the front legs pushed down | All jump, CPG and PID loops now use the diagonal pairs |
| 6 | The robot slammed its belly on the desk in `Rest`, `Dead` and `Swim` | Mechanical / battery | `setServoAngle(..., 90)` in one step folded all 4 feet at full servo speed (`0.1s/60°`), so the heavy battery compartment dropped freely | Movements now ease in and out along a 50 Hz cosine curve ([`smoothMoveServosTo()`](../include/movements/movement-common.h)) over `750–800 ms`, then `relaxServos()` runs at touchdown |
| 7 | The servos stayed hot and drained the battery while the robot stood still | Power / heat | Idle servos kept drawing holding current (`200–400 mA`), and the ESP32 and OLED never slept | Two steps: the servos relax after 30 s (`pca9685.setPWM(ch, 0, 0)`), and after 15 min everything goes into deep sleep (`pca9685.sleep()` + `SSD1306_DISPLAYOFF` + `esp_deep_sleep_start()`) |
| 8 | Walking was jerky, shook the body and slipped in place | Gait math | Separate `setServoAngle()` + `delay(200)` steps moved the servos at full speed and stopped them hard at every keyframe | A 50 Hz sine-wave CPG (central pattern generator) with `20 ms` frames and a $90^\circ$ phase shift ($\text{Hip} = \sin\phi$, $\text{Foot} = \max(0, \cos\phi)$) |
| 9 | The robot drifted left or right on long walks | Control | Hobby servos don't all run at the same speed and floor friction varies, so the heading drifts when there is no compass or gyro to correct it | `imu_walk` works out the yaw rate ($\omega_z$) from the gyro and gravity, integrates it, and uses a yaw PID to change the left and right stride at 50 Hz |
| 10 | Self-righting threw the robot on its back, or just waved its feet (the "windshield wiper" bug) | 3D kinematics | 1) Moving the floor feet to `90°` threw the body onto its back. 2) With the floor hips at `90°`, the feet swept parallel to the table, because the foot hinge turns with the hip. 3) `asin(ax)` read `0°` both upright and upside down (`180°`) | 1) The real 3D tilt, $\theta_{\text{tilt}} = \arccos(\hat{g}_{\text{now}} \cdot \hat{g}_{\text{base}}) \in [0^\circ, 180^\circ]$. 2) The floor hips lock parallel to the spine (`0°/180°`) before the feet sweep. 3) A closed-loop solver with 4 basic moves (`P1–P4`) |
| 11 | The active "shock absorber" for falls might strip servo gears after repeated drops *(2026-12-07: the active version is back as a setting, `SHOCK_ABSORBER_ACTIVE`. The servo failures were torn solder joints, so this risk is unproven, not disproven)* | Gearbox | If the servos are powered (`PWM ON`) when a falling robot hits the table, the impact turns the `180:1` gearbox against the motor and can shear teeth | The robot went limp (`relaxServos()`) on a drop (`<0.35g`) or an impact (`>2.6g`), so the gears could turn freely |
| 12 | `main.cpp`, `movement-sequences.h` and `imu-sensor.h` got too big to find anything in | Code structure | Single headers passed `1,000+` lines as gaits, PID labs and RL modes were added | Split into [`include/movements/`](../include/movements/) (`movement-common.h`, `static-poses.h`, `dynamic-gaits.h`) and [`include/sensors/`](../include/sensors/) (`mpu6050-driver.h`, `imu-modes.h`) |
| 13 | The XIAO ESP32C3 reset at random during hard moves, even with 2 separate power supplies | Ground bounce / short | 1) The loose XIAO board bounced into the exposed PCA9685 pins. 2) `writeMicroseconds()` started all 8 servo pulses at the same moment (`tick = 0`), and the `4A` spike shifted the shared `GND` wire ($\Delta V_{\text{GND}} = I \times R_{\text{wire}}$) | 1) Servo pulses now start one after another, `450 ticks` / `2.2 ms` apart ([`writePhaseStaggeredUs()`](../include/servo-controller.h)), so only 1 servo turns on at a time. 2) Tape or mount the XIAO, and wire all grounds to one point |

## The longer explanations

### Why `R4` and `L3`, and not the others (problem 1)

Two servos stopped working at different times: first `R4` (rear right foot), later `L3` (front left foot).

> Update, 2026-12-07: both turned out to have torn solder joints, and they work again after resoldering (see [CHANGELOG.md](../CHANGELOG.md)). What follows is what we thought at the time. The narrower pulse limits stayed.

The first suspect was the original `732–2929 µs` pulse range. The original firmware used `servos[i].attach(pin, 732, 2929)`, but a standard MG90S or SG90 reaches its physical `180°` stop at about `2400 µs`. Sending `2929 µs` pushes the motor against that stop at full stall power.

That didn't explain why `R4` and `L3` still failed after we switched to `500–2400 µs`, while `R3` and `L4` were fine. The difference is the stand pose. In every `Stand`, `Walk` and `Balance` pose, `R3` and `L4` stand at `180°` (`2400 µs`), and `R4` and `L3` are the only two servos that stand at `0°` (`500 µs`).

On many cheap 9g servos, `500 µs` asks for a position slightly past the internal `0°` stop, or presses the printed leg against the hip bracket at about `560 µs`. The servo never gets there, so it draws full stall current (`600–800 mA`) for as long as the robot stands.

What we changed:

- `SERVO_MIN_PULSE_US` is now `580 µs` and `SERVO_MAX_PULSE_US` is `2320 µs` in [`include/config.h`](../include/config.h). The `80 µs` margin (about `6°`) moves the foot tip by less than `1.5 mm`, so you can't see it, and `L3` and `R4` no longer stall at the end of their range.
- [`disableServoChannel(6)`](../include/servo-controller.h) switches `L3` off. With the 3-leg PID balance (`imu_3leg`) and a 2-leg balance (`imu_2leg`) on the healthy `R3 + L4`, the robot could still balance while `L3` was broken.

### The XIAO ESP32C3: no serial output, and a shared I2C bus (problem 2)

We moved from a normal ESP32 DevKit to a Seeed Studio XIAO ESP32C3, with a PCA9685 servo driver (`0x40`), an SSD1306 OLED (`0x3C`) and an MPU6050 IMU (`0x68`). The serial monitor was dead, and starting the OLED made the servos stop responding.

There were two causes:

1. The ESP32-C3 has USB built in and doesn't use an external CP2102 chip. Without `-DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`, `Serial.print()` goes to the UART pins and never reaches the USB-C cable.
2. `display.begin(SSD1306_SWITCHCAPVCC, 0x3C)` uses `periphBegin = true` by default. That calls `Wire.begin()` again with the default pins, after `initServos()` had already set up `Wire.begin(6, 7)`.

We added the USB-CDC flags to [`platformio.ini`](../platformio.ini) and passed `periphBegin = false` in [`include/screen/face-display.h`](../include/screen/face-display.h):

```cpp
display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, true, false);
```

### The blank 68 KB control page (problem 4)

After we added new tabs to [`include/captive-portal.h`](../include/captive-portal.h), opening `http://192.168.4.1` on an iPhone or a laptop showed a white screen (`Content-Length: 0`).

`WebServer::send(200, "text/html", index_html)` turns `const char index_html[] PROGMEM` into an Arduino `String` in RAM. Once the page passed about `65 KB`, the ESP32 still had enough free RAM in total (about `140 KB`), but no single free block of `68 KB` while the Wi-Fi buffers were in use. The `String` allocation failed without an error and an empty page went out.

[`handleRoot()`](../include/network-manager.h) now sends the page from flash in `2048-byte` chunks with `client.write_P()`, so serving it uses no heap memory.

### The "windshield wiper" bug in self-righting (problem 10)

When the robot tipped $90^\circ$ onto its side, waving the feet on the floor side (`L3/L4` or `R3/R4`) with the hips near `90°` moved the feet back and forth without lifting the body.

Each foot servo (`R3, R4, L3, L4`) sits on the end of a hip servo horn (`R1, R2, L1, L2`), so the foot's hinge turns whenever the hip turns. With a floor hip at `90°`, pointing sideways into the table, the foot's axis points straight into the table too. The leg then sweeps parallel to the table like a windshield wiper and gives no upward push.

On top of that, `asin(ax - baseAx)` returns `0°` both when the robot is upright and when it is completely upside down (`180°`).

What we changed:

1. The angle from upright (`0°–180°`) now comes from a dot product, $\theta_{\text{tilt}} = \arccos(\hat{g}_{\text{now}} \cdot \hat{g}_{\text{base}})$.
2. Before the floor feet sweep (`P1` / `P3`), the floor hips lock at `0° / 180°`, parallel to the spine. The foot hinges then line up with the roll axis and push straight into the table.
3. We added two hip-snap moves (`P2` / `P4`), and a tester for all 4 moves in the `⚖️ PID` tab.

### Protecting the servos from drops and hard landings (problems 6 and 11)

Folding the feet to `90°` quickly in `Rest` slammed the battery compartment onto the desk. Keeping the servos stiff (`PWM ON`) during a fall, or after the robot has settled in `Rest`, has the opposite problem: the shock and the pressure from the table go straight into the small `180:1` gears.

- For `Rest` and `Dead`, the legs lower along a 50 Hz cosine curve ($s = \frac{1-\cos(\pi t)}{2}$) over `750–800 ms`, moving with gravity. `120 ms` after touchdown, `relaxServos()` turns the PWM off (`0 mA`), so the servos are limp once the belly is on the table.
- For drops (`<0.35g`) and hard impacts (`>2.6g`), [`updateImuReactions()`](../include/sensors/mpu6050-driver.h) called `relaxServos()` right away, so the motors were limp before the impact. Since 2026-12-07 this is what happens with `SHOCK_ABSORBER_ACTIVE 0`. With `1`, the robot bends its knees instead (see problem 11).

## How much weight can the servos carry?

Use this when you make the body bigger or choose a LiPo battery, so the 4 foot servos (`R3, R4, L3, L4`) don't overload or strip their gears.

### Only the foot servos carry the weight

The hip servos (`R1, R2, L1, L2`) turn around a vertical axis, so gravity puts almost no torque on them ($\approx 0$). They only work against floor friction. The foot servos hold up the robot's whole weight ($M_{\text{total}}$).

### Torque on one foot servo

- $M_{\text{total}}$ is the mass of the whole robot in grams: body, 8 servos, PCB and battery.
- $N_{\text{legs}}$ is how many feet are on the ground at the hardest moment:
  - $4$ when standing or balancing on 4 legs
  - $3$ in the crawl gait or the 3-leg balance
  - $2$ in the trot gait, the 2-leg balance or pushups
- $L_{\text{foot}}$ is the length of the lower leg, from the foot servo screw to the toe tip ($\approx 4.5\text{ cm}$ on this robot).
- $\alpha$ is the knee angle measured from straight down: about $15^\circ$ when standing tall at `175°/5°`, about $65^\circ$ in a deep crouch, and $90^\circ$ when horizontal.

$$\tau_{\text{servo}} = \left(\frac{M_{\text{total}}}{N_{\text{legs}}}\right) \times L_{\text{foot}} \times \sin(\alpha) \quad [\text{in g}\cdot\text{cm}]$$

### Safe torque limits (35–40% of stall)

Don't run a hobby servo above 40% of its datasheet stall torque for more than a few seconds, or the motor brushes overheat.

- SG90 (9g, plastic gears, `1.6 kg·cm` stall at 5V): safe up to `550 g·cm` (`0.55 kg·cm`)
- MG90S (13g, metal gears, `2.2 kg·cm` stall at 5V): safe up to `800 g·cm` (`0.80 kg·cm`)

### Maximum robot weight ($L_{\text{foot}} = 4.5\text{ cm}$)

| Pose or gait | Legs on the ground | Knee angle ($\alpha$) | Lever arm ($L_{\text{foot}}\sin\alpha$) | Max weight, SG90 | Max weight, MG90S |
| :--- | :---: | :---: | :---: | :---: | :---: |
| Tall stand or walk on 4 legs | $4$ | $20^\circ$ (`~165°/15°`) | $1.54\text{ cm}$ | $\le 1,400\text{ g}$ (very safe) | $\le 2,000\text{ g}$ (very safe) |
| Trot, or tall 3-leg balance | $2\text{–}3$ | $25^\circ$ (`~160°/20°`) | $1.90\text{ cm}$ | $\le 580\text{ g}$ | $\le 840\text{ g}$ |
| 2-leg diagonal balance (20° flex) | $2$ | $25^\circ$ (`~160°/20°`) | $1.90\text{ cm}$ | $\le 550\text{ g}$ | $\le 800\text{ g}$ |
| Deep crouch, lion stalk or pushup | $2\text{–}4$ | $65^\circ$ (`~115°/65°`) | $4.08\text{ cm}$ | $\le 270\text{ g}$ (2 legs) / $540\text{ g}$ (4 legs) | $\le 390\text{ g}$ (2 legs) / $780\text{ g}$ (4 legs) |

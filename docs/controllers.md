# 🎮 Controllers

[← Back to the README](../README.md)

Ways to drive Coconut besides the phone app: the "Come Here" Wi-Fi homing mode, the Coconut Remote (an Atech board you tilt to steer), and a Bluetooth gamepad.

---

## 📍 "Come Here" (Wi-Fi Signal Homing)

Open the phone page → **🕹️ Steer** → **📍 Come Here**. Coconut measures how strongly its Wi-Fi access point hears your phone, then:
1. **Scans:** stands still, turns in 8 steps of 45°, averages the signal 1.2 s at each heading (face: thinking).
2. **Walks** toward the strongest heading for 5 s, then scans again.
3. **Stops** when the signal reaches the *arrive* target (slider on the card, default −45 dBm) and shows a happy face.

Keep the page open while it runs (the page's polling keeps the phone's signal reading fresh). The serial monitor prints a `[Scan] … contrast X dB` line after every scan; a contrast under 3 dB means the robot cannot tell direction in that spot — a 5×5 cm piece of aluminium foil behind the antenna (toward the tail) usually fixes it. The optional handheld controller (`[env:controller]`) does the same with a physical button and its own OLED.

---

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

## 🎮 Bluetooth Gamepad (Stadia)

Coconut can pair with a Stadia controller over Bluetooth (code: [`include/gamepad/`](../include/gamepad/)). Serial commands: `pad` (status), `pad raw` (print raw reports), `pad debug` (print every device heard), `pad forget` (delete the pairing). The full list is in [Firmware → Serial CLI Commands](firmware.md#3-serial-cli-commands-usb-115200-baud).

---

[← Back to the README](../README.md)

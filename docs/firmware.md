# 💻 Firmware

[← Back to the README](../README.md)

The robot's program: how the code is organised, how to build and upload it, and every command you can type into the serial monitor.

---

## 📁 Codebase Structure

**The full map is [CODE_MAP.md](../CODE_MAP.md)**: how the code runs, what every folder is for, naming patterns, and an "I want to change… → file + name" table. It is checked against the code by `python3 tools/check_code_map.py`, so it stays true. In short:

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

---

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

[← Back to the README](../README.md)

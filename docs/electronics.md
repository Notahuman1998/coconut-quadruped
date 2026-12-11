# ⚡ Electronics

[← Back to the README](../README.md)

The boards, which pin does what, and how to power Coconut safely. **The one rule to remember:** the servos get their own power supply, never the brain's.

---

## 🛠️ Hardware & Pinout

### 0. Boards
| Role | Board | Set in |
| :--- | :--- | :--- |
| Robot brain | **Seeed XIAO ESP32-S3** (8 MB flash + 8 MB PSRAM) | `platformio.ini` → `[env:esp32dev]`, names in `config.h` section 1 |
| Handheld controller (optional) | **Adafruit HUZZAH32 Feather** + 0.96" I2C OLED + button | `platformio.ini` → `[env:controller]` |

All GPIO numbers below live in [`include/config.h`](../include/config.h) (section 3 for the robot, section 9 for the controller).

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

> **Note:** By default the 8 servos are driven by a **PCA9685** board over I2C (channels 0–7). The table above only applies when `USE_PCA9685` in `config.h` is commented out. Other pinouts (Distro Board V1/V2/V3, Lolin S2 Mini) are listed in [`include/config.h`](../include/config.h) section 3c.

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

[← Back to the README](../README.md)

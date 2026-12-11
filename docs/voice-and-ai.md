# 🎤 Voice & AI

[← Back to the README](../README.md)

All the ways to talk to Coconut: your phone's keyboard mic, words you teach the robot's own microphone, clap commands, and full conversations through the Gemini Live API.

---

## 🧠 Brain Tab: Voice From the Phone, Taught Words & Crazy Modes

### 🗣️ Talk to Coconut with the phone's microphone
Works on the robot's own Wi-Fi with no internet and no robot mic. Open **🧠 Brain**, tap the text box, tap the **🎤 key on the phone keyboard** and speak (*"hey coconut"*, *"walk"*, *"backpack"*, *"come here"*, *"dance to the music"*, *"stop"*…). Typing works too. Why the keyboard: browsers block direct microphone access on a non-HTTPS page such as `http://192.168.4.1`, but keyboard dictation is allowed everywhere. The phrase → command table is [`include/voice/phrases.h`](../include/voice/phrases.h); add your own lines. "walk / left / right / back" stop by themselves after 5 s.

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
1. Open [`tools/simulator.html`](../tools/simulator.html) in Chrome or Edge.
2. Click **`🎙️ Voice Control: OFF`** in the top bar to switch it to **`🎙️ Voice: LISTENING...`**.
3. Say *"Lion"*, *"Spin left"*, *"Vortex"*, *"Smooth trot"*, *"Moonwalk"*, *"Dance"*, *"Wave"*, *"Play dead"*, or *"Stop"* and watch the 3D robot respond immediately!

### 2. Full Conversational AI with Gemini Live API (`extras/gemini_voice/voice_control.py`)
This add-on is parked in [`extras/`](../extras/README.md) (it needs a Gemini API key). [`voice_control.py`](../extras/gemini_voice/voice_control.py) uses the official `google-genai` SDK and **`gemini-3.8-live`** with **non-blocking Function Calling (`behavior="NON_BLOCKING"`)**:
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

[← Back to the README](../README.md)

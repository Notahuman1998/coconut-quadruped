# Extras: parked add-ons

**You do not need anything in this folder to build, flash or play with Coconut.**

These are experiments we built for hardware or accounts we do not have right now. They are kept here, unchanged, in case we need them again. Nothing in the robot firmware (`src/`, `include/`) uses them, so you can ignore this folder, or delete any part of it.

| Folder | What it is | What it needs |
| --- | --- | --- |
| [`glasses/`](glasses/README.md) | Control Coconut from **Meta Ray-Ban Display** glasses: menus on the lens, head-tilt steering, games, and friends joining from their phones (crowd voting). | Meta Ray-Ban Display glasses + Neural Band, the Atech controller, a laptop running `relay.py`, and the `cloudflared` app |
| [`uno_q_brain/`](uno_q_brain/README.md) | A camera "brain": a webcam on an **Arduino UNO Q** looks down at the floor, finds Coconut by a paper marker on its back, and walks it to where you click. | Arduino UNO Q, a USB webcam, printed markers (in `markers/`) |
| [`gemini_voice/`](gemini_voice/) | Talk to Coconut with **Google Gemini**: `gemini_hello.py` is a first test of your key; `voice_control.py` is a full live voice chat that also moves the robot and lip-syncs its face. | A Gemini API key (`export GEMINI_API_KEY=...`, never written in a file), Python, `pip install -r requirements.txt` |
| [`old_web_simulator/`](old_web_simulator/) | `sim_main.cpp`: an old single-file version of the robot code for online ESP32 simulators (like Wokwi). **Out of date** compared with the real firmware. | An online ESP32 simulator |

## Bringing one back

Each folder works from where it is now. Run the commands from the project folder, for example:

```bash
python3 extras/glasses/relay.py             # glasses
python3 extras/gemini_voice/gemini_hello.py # Gemini key test
```

Each folder's own README explains the setup in detail. The `uno_q_brain` folder is copied to the UNO Q board itself; its README shows how.

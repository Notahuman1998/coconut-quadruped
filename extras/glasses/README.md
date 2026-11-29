# Coconut on Meta Ray-Ban Display glasses

Control Coconut from the lens with the Neural Band and your head, play games with it, and let friends join in from their phones.

```
glasses app   → internet → laptop (relay.py) → USB cable → controller → Wi-Fi → robot
friends' phones → internet → laptop (relay.py)   (crowd voting)
```

Nothing changes on the robot. The controller needs the firmware from 2026-11-15 (it adds the head-lean command): `pio run -e controller_atech -t upload`, with `relay.py` stopped while it uploads.

| File | What it is |
| --- | --- |
| `index.html` | The app on the glasses |
| `relay.py` | Laptop program that links everything |
| `host.html` | Big screen for the laptop: QR code and live votes |
| `join.html` | The page friends get on their phone |
| `qr.swift` | Draws the QR code with macOS's own generator |

## What's in the app

Swipe moves the highlight, pinch chooses. On the live screens, **two quick pinches go back**.

| Tile | What it does |
| --- | --- |
| **Moves** | Wave, dance, party, wiggle, sit, stand, stop |
| **Drive** | Swipe up / down = walk forward / back, swipe left / right = turn, pinch = stop |
| **Head → Lean** | Coconut's body leans the way your head leans |
| **Head → Steer** | Nod forward = walk, lean back = reverse, tilt left / right = turn, level = stand still |
| **Games** | Four games, below |
| **Crowd** | Turns phone voting on and off, and shows the live votes |
| **STOP** | Stops the robot |

In the Head screens, a pinch sets "this is level". If a direction feels backwards, swipe up to flip nod, or swipe down to flip left / right. The app remembers it.

### Games

| Game | How it plays |
| --- | --- |
| **Says** | Coconut does a row of moves. Watch the real robot, then repeat them with swipes: left = left leg wave, right = right leg wave, up = bow, down = wiggle. One more move every round. |
| **Beat** | Arrows fall down the lens. Swipe each one when it reaches the line. Coconut dances while you play, and parties if you hit 70%. |
| **Balance** | Tilt your head to keep the ball on a shrinking plate. Coconut leans with you the whole time. |
| **Wheel** | Pinch to spin a wheel of dares for the group ("EVERYBODY WAVE!", "DANCE OFF!"). Coconut does the dare too. |

### Crowd voting

1. `relay.py` opens the big-screen page on the laptop. It shows a QR code.
2. Friends scan it. Their phone shows eight moves.
3. On the glasses, open **Crowd** and pinch to start.
4. Everyone taps a move. Every 7 seconds the favourite wins and Coconut does it.

Phones can only vote for the eight listed moves. Walking is not on the list, in case Coconut is on a table. STOP on the glasses always works.

## One-time setup

1. **Tunnel tool** on the laptop: `brew install cloudflared`. It gives the laptop a public HTTPS address; the glasses only load HTTPS pages.
2. **Developer Mode** on the iPhone: Meta AI app → **Settings → App Info** → tap the **App version** number 5 times → **Enable**.
3. Check the versions: Meta AI app **v272 or newer**, glasses software **v125 or newer** (Devices → your glasses → gear → General → About → Release Version).

## Every time

1. Turn the robot on. Plug the controller into the laptop.
2. Close the PlatformIO serial monitor and the Coconut Chaos tab. Only one program can use the USB port.
3. Run `python3 extras/glasses/relay.py`. It prints three ways to add Coconut to the glasses. Use any one:
   - **a) Install link** (`fb-viewapp://…`). It is copied automatically: paste it into Safari's address bar on the iPhone and go.
   - **b) Install page** (`https://…/install`): open it on the iPhone and tap the button.
   - **c) "Add a web app"** at the bottom of Devices → your glasses → App connections, if your app shows it.
4. Confirm on the phone, then open Coconut on the glasses.

The addresses change every time `relay.py` starts, so step 3 is needed again after a restart. Leave it running during a demo.

## Try it without the glasses

`relay.py` prints a `http://localhost:8140/<key>/` link. Open it on the laptop: arrow keys are swipes, Enter is a pinch, two quick Enters go back. The laptop has no head sensor, so in the Head screens and Balance the arrow keys tilt instead. `--no-tunnel` skips the public address.

## The light in the top-left corner

| Light | Meaning |
| --- | --- |
| Green, "robot ready" | Everything is linked |
| Yellow, "robot is off" | The controller answers but isn't linked to the robot |
| Red, "no controller" | The controller isn't plugged in, or another program has the USB port |
| Red, "laptop offline" | `relay.py` stopped, or the address is old |

## Change things

- **Menu tiles and dares:** the `S.moves` list and `DARES` in `index.html`.
- **Moves phones can vote for:** `CROWD_MOVES` in `relay.py`.
- A robot command that is new to the glasses must also be in `ALLOWED` in `relay.py`.

## If something is off

- **Head screens say "no head sensor here":** the glasses aren't giving the page motion data. Swipes still tilt, so everything stays playable.
- **A swipe does nothing:** the bottom line shows `input: …` for any gesture the page doesn't know.
- **"wrong key":** the address is missing its key part, or is from an earlier run.
- **Safety:** anyone with the glasses address can move the robot while `relay.py` runs. Stop it with Ctrl+C when you're done.

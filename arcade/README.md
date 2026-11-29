# Coconut Chaos and Coconut Says (laptop games)

Two games in the browser, played with the Coconut controller, for 1 or 2 players.

- **Coconut Chaos:** each round is a 5-second mini-game that shouts one word at you (BALANCE! SHAKE! BLOW!). Win and the next one comes faster. Four misses and it's over.
- **Coconut Says:** a memory game. Watch a row of moves, then do them in the same order with the controller. One more move every round.

The robot joins in when it is on: it cheers, shrugs, plays dead on game over, acts out the newest move in Coconut Says, and one mini-game makes you look away from the screen at the real robot.

## Start it (USB cable, easiest)

1. Upload the controller firmware once: `pio run -e controller_atech -t upload`
2. **Close the PlatformIO serial monitor.** Only one program can use the USB port.
3. Open `arcade/index.html` in **Chrome** (double-click it, or drag it into Chrome).
4. Click **Connect controller (USB)** and pick the port (`usbmodem…`).

The controller switches to ARCADE mode by itself (purple button light). The box on the title screen shows the live tilt, buttons, shake and mic, so you can see the link works before you play. Press a button to start.

Chrome remembers the port, so next time it connects by itself. The laptop keeps its normal Wi-Fi: the robot is reached through the controller.

## Start it without the cable (Wi-Fi)

1. Power the controller from a power bank and turn the robot on.
2. Join the robot's Wi-Fi (`Coconut_Controller`) on the laptop.
3. `python3 arcade/server.py`

If the controller isn't found, give its address: `python3 arcade/server.py --controller 192.168.4.x`. This path was only tested with a simulated controller, not the real one yet.

## Choosing the game and the players

On the title screen:

- **Left button** switches between Chaos and Says. **Right button** starts.
- **Player 2 joins by pressing a button** on the second controller. Pressing again leaves.

## Two players

Plug in a second board and click **Add another controller**. The big controller is always player 1.

The second board is a small Atech board with its own firmware (`src/pad_lite`): left button on port 2, right button on port 5, orientation sensor on port 11, LED grid on port 13. Upload it once, with only that board plugged in or with its port named:

```bash
pio run -e pad_lite -t upload --upload-port /dev/cu.usbmodemXXXX
```

How two players works:

- **Chaos:** both players get the same mini-game side by side, with the same layout, each with 4 coconuts. A few mini-games put both players in one picture instead (two crabs dodging on the same beach). The first player to lose all coconuts loses.
- **Says:** both repeat the same row at the same time, each on their own side. A mistake costs a heart, and whoever runs out of hearts first loses.
- The microphone mini-games (BLOW, SHHH) are left out with 2 players, because the small board has no microphone.

## No controller? Keyboard

| | Tilt | Buttons | Shake | Blow |
| --- | --- | --- | --- | --- |
| Player 1 | arrows | `Z` / `X` | `S` | `B` |
| Player 2 | `I` `J` `K` `L` | `N` / `M` | `H` | |

`Space` starts. A player without a controller uses the keyboard, so you can also play 2 players with one controller and the keyboard.

## Coconut Says moves

Left button, right button, tilt left, tilt right, shake, tilt forward, tilt back. The first rounds use only the first four. Come back to level between two tilts. You have 3 hearts and 3.5 seconds per move.

## The mini-games

| Game | What you do |
| --- | --- |
| BALANCE! | Tilt to keep the coconut on the plank |
| DON'T SPILL! | Keep the soup bowl level while it rocks |
| SHAKE! | Shake the coconuts off the palm tree |
| BLOW! | Blow on the microphone to put out the candles |
| SHHH! | Don't move and don't make a sound |
| CATCH! | Tilt to move the basket under 3 falling coconuts |
| DODGE! | Tilt any way to run the crab out of the shadows |
| POUR! | Tilt right to pour, stop inside the green band |
| SMASH! | Hit L, R, L, R as fast as you can |
| WAIT FOR IT... | Press the side that lights up. Too early loses |
| STEER! | Tilt through three gaps in the rocks |
| POP IT! | Tilt to aim, press a button to pop the balloons |
| ROCK-A-BYE! | Rock the controller left and right |
| WATCH COCONUT! | The real robot waves a leg: press that side. Only when the robot is linked |

## Handy links

- `index.html?np=2` starts with 2 players, `index.html?mode=says` starts on Coconut Says.
- `index.html?g=balance` practises one game forever (use any id: `balance spill shake blow shhh catch dodge pour smash reflex steer aim rock robot`).
- `index.html?demo` plays by itself, for showing it off.
- `index.html?selftest=1` runs every game with a computer player and prints the results.

## If something is off

- **"port busy":** the PlatformIO monitor (or another tab) has the port. Close it and reload.
- **Tilt goes the wrong way:** Settings → flip or swap the tilt directions.
- **BLOW or SHHH are unfair in a loud room:** Settings → turn off microphone games.
- **No sound:** click the page once. Browsers only allow sound after a click or key press.
- **Robot doesn't react:** the title box must say "robot linked". The robot has to be on and the controller connected to it.

## Add your own mini-game

Each game is one object in the `G` list in `index.html`, about 20 lines: `init`, `step` (return `true` = won, `false` = lost), `draw` and `ai` (a perfect player, used by the demo and the self-test). Copy `rock` as a start. It works for 2 players without extra code. For a game with both players in one picture, copy `dodge` (`shared: true`). The controller side is `src/controller_atech/arcade.h`.

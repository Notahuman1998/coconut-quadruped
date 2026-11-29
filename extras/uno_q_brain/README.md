# UNO Q camera brain (temporary)

A webcam on the Arduino UNO Q looks down at the floor, finds Coconut by a paper marker on its back, and walks it anywhere you click, to you, or after you.

**Delete-friendly:** nothing outside this folder uses it, and the robot firmware is unchanged. The brain sends the same UDP packets as the handheld controller (`DRIVE …`, `CTRL <seq> stop`). When you return the board, run `rm -rf extras/uno_q_brain`.

| File | What it is |
| --- | --- |
| `brain.py` | The program: camera → marker tracking → steering → dashboard on port 8080 |
| `make_markers.py` | Writes the two printable markers to `markers/` (already generated) |
| `self_test.py` | Checks OpenCV and the steering logic with no camera or robot |
| `calibration.json` | Created by "Calibrate turning" and remembers which way the robot spins |

## Do it in this order

### 1. Print the markers (on the laptop)
Print `markers/marker0_robot.png` about **5–8 cm wide** and tape it **flat on Coconut's back** with the arrow pointing to the robot's front. Print `markers/marker1_you.png` bigger (10–15 cm) to hold. Keep the white border.

### 2. Set up the UNO Q while it still has internet
Plug the **powered USB-C hub** into the UNO Q, then the charger and the webcam into the hub. On the UNO Q's terminal (SSH from the laptop, or App Lab's terminal):

```bash
sudo apt update && sudo apt install -y python3-opencv python3-numpy
```
Then copy this folder over from the laptop (replace the user and IP with yours):
```bash
scp -r extras/uno_q_brain arduino@<uno-q-ip>:~/
```

### 3. Test the camera, still on the venue Wi-Fi
```bash
cd ~/uno_q_brain
python3 self_test.py            # should end with ALL GOOD
ls /dev/video*                  # the webcam should be listed
python3 brain.py --dry-run      # prints the dashboard address
```
Open the printed address on the laptop. You should see the video, with a box and arrow on the robot marker. Put the robot under the camera, about 1–1.5 m up, pointing straight down, in good light. If you don't see video, try `--camera 1` or `--camera 2`.

### 4. Join Coconut's Wi-Fi
```bash
sudo nmcli dev wifi connect Coconut_Controller password 12345678
hostname -I                     # note this IP (192.168.4.x)
```
The SSH session over the venue Wi-Fi drops now. Join `Coconut_Controller` on the laptop too, then SSH back in to the new IP. If you missed the IP, try `arp -a` on the laptop.

The robot's Wi-Fi allows about **4 devices** (laptop, UNO Q, phone, controller). Disconnect one if something can't join.

### 5. Run it for real
```bash
python3 brain.py
```
Open `http://<uno-q-ip>:8080` on the laptop and do these:
1. **Calibrate turning** (do this once). Coconut spins right for 2.5 s while the camera watches which way it turns. The result is saved.
2. **Click on the video.** Coconut turns towards the spot, then walks there.
3. **Come to me** / **Follow me:** hold marker 1 where the camera can see it.
4. **STOP** whenever you need to. Coconut also stops by itself within a second if the camera loses it or the program quits.

## If something is off
- **It turns the wrong way:** press Calibrate again with the marker in view.
- **It walks off at an angle:** the marker arrow isn't lined up with the robot's front. Re-tape it.
- **It stops too early or too late:** change `ARRIVE` at the top of `brain.py`. The values are measured in robot-marker widths.
- **It wobbles between turning and walking:** raise `TURN_START` or lower `TURN_DONE`.
- **Nothing moves but the dashboard says `DRIVE …`:** the UNO Q isn't on `Coconut_Controller`, or the robot is off.

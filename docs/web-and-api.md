# 📱 Web Studio & API

[← Back to the README](../README.md)

The phone app Coconut serves from its own Wi-Fi, and the web API that lets programs (Python, ROS, AI) control it.

> **Make moves and map the controller without code:** open `http://192.168.4.1/studio` (code: [`include/studio/`](../include/studio/)).

---

## 📱 Web Controller: "Warm Cozy Studio"

When you connect your phone or laptop to the robot's Wi-Fi network, the Captive Portal opens automatically (or navigate to `http://192.168.4.1` or `http://sesame-robot.local`).

* **Default Wi-Fi SSID:** `Coconut_Controller`
* **Default Password:** the `AP_PASS` value in `include/config.h` (change it before you share your robot)

### Web App Tabs
1. **🕹️ Steer:** Tactile D-Pad (Forward, Backward, Left, Right, Emergency Stop), quick shortcuts (Stand, Rest, Pack, Coconut Party, Army Crawl, Sprinkler…), the **📍 Come Here** card (live signal, arrive target, last scan) and the **🎤 Sound Commands** card (live mic level, burst counter, on/off).
2. **🐾 Poses:** Categorized into:
   * *Friendly & Expressive:* Stand, Rest, Wave, Dance, Cute, Bow, Swim, Point.
   * *Playful & Energetic:* Pushup, Worm, Shake, Shrug, Crab Walk, Freaky, Play Dead.
   * *Dynamic Gaits & Grooves:* Diagonal Trot, Moonwalk, Prowl Sneak, Tail Wiggle, Body Twist, Puppy Hop.
3. **🎭 Faces:** Real-time OLED expression triggers (Happy, Love, Sleepy, Pleading, Surprised, Thinking, Excited, Confused, Feisty, Chatty, Blink).
4. **⚙️ Studio:** Wi-Fi provisioning (join home network), real-time 8-servo joint trim calibration sliders, motion speed/delay settings, and color theme picker.

---

## 🔌 API & Integration

Sesame exposes a REST API so you can control it programmatically from Python, Node.js, or curl.

### 1. POST Command (`/api/command`)
Send poses, movements, or change facial expressions:

```bash
# Trigger a pose or gait
curl -X POST http://192.168.4.1/api/command \
     -H "Content-Type: application/json" \
     -d '{"command": "trot"}'

# Change OLED facial expression without moving
curl -X POST http://192.168.4.1/api/command \
     -H "Content-Type: application/json" \
     -d '{"face": "happy"}'

# Trigger movement and emotion together
curl -X POST http://192.168.4.1/api/command \
     -H "Content-Type: application/json" \
     -d '{"command": "wave", "face": "talk_happy"}'
```

### 2. GET Status (`/api/status`)
```bash
curl http://192.168.4.1/api/status
```
Returns:
```json
{
  "currentCommand": "",
  "currentFace": "happy",
  "networkConnected": false,
  "apIP": "192.168.4.1"
}
```

### 2b. Homing & Microphone (`/api/homing`, `/api/mic`)
```bash
curl "http://192.168.4.1/api/homing?start=1"      # robot starts coming to the phone
curl "http://192.168.4.1/api/homing?stop=1"
curl "http://192.168.4.1/api/homing?arrive=-50"   # change the arrive target (dBm)
curl  http://192.168.4.1/api/mic                  # {"level":-41.2,"floor":-58.0,"bursts":0,"lastCommand":"party",...}
curl "http://192.168.4.1/api/mic?enable=0"        # switch sound commands off
curl "http://192.168.4.1/api/say?text=hey%20coconut"   # phrase -> command (what the phone voice box uses)
curl "http://192.168.4.1/api/voice?teach=0"       # next utterance becomes an example for word slot 0
curl "http://192.168.4.1/api/brain?alive=1"       # alive mode on
```

---

[← Back to the README](../README.md)

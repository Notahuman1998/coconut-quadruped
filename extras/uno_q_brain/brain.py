#!/usr/bin/env python3
"""
Coconut camera brain  (runs on the Arduino UNO Q, or any Linux/Mac with a webcam)
=================================================================================
A webcam looks DOWN at the floor. A printed ArUco marker is taped on the robot's
back (ID 0, arrow pointing to the robot's front). You can hold a second marker
(ID 1) so the robot can find you.

The script:
  1. finds both markers in every camera frame (OpenCV ArUco),
  2. works out where the robot is and which way it faces,
  3. steers it with the SAME UDP packets the handheld controller already uses
     ("DRIVE cpg_trot / spin_left / spin_right", "CTRL <seq> stop") - so the
     robot firmware does not need any change,
  4. serves a dashboard: http://<this-board-ip>:8080  (live video, click to go).

Usage:
  python3 brain.py                 # camera 0, robot at 192.168.4.1
  python3 brain.py --dry-run       # camera + dashboard only, prints commands instead of sending
  python3 brain.py --camera 1      # another camera index (or a video file / URL)

Nothing here is needed by the robot. Delete the whole uno_q_brain folder when you are done.
"""

import argparse
import json
import math
import os
import socket
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import cv2
import numpy as np

ROBOT_ID = 0           # marker on the robot's back
PERSON_ID = 1          # marker you hold ("come to me" / "follow me")
ROBOT_PORT = 4210      # HOMING_UDP_PORT in include/config.h
DRIVE_CMDS = ("cpg_trot", "cpg_rev", "spin_left", "spin_right")
DRIVE_RESEND_S = 0.10  # robot stops by itself ~0.9 s after the last DRIVE packet
LOST_AFTER_S = 0.5     # marker not seen for this long = "can't see the robot"

TURN_START = math.radians(35)   # facing more than this away from the target -> turn on the spot
TURN_DONE = math.radians(12)    # turned until within this -> walk forward
ARRIVE = {"goto": 1.6, "come": 3.0, "follow": 3.0}   # stop distance, in robot-marker widths
FOLLOW_RESUME = 1.6             # follow restarts when the person is this many times further away

HERE = os.path.dirname(os.path.abspath(__file__))
CAL_FILE = os.path.join(HERE, "calibration.json")


def wrap(a):
    """Angle -> -pi..pi"""
    return (a + math.pi) % (2 * math.pi) - math.pi


# ---------------------------------------------------------------------------
# Marker detection
# ---------------------------------------------------------------------------
class Pose:
    def __init__(self, pts):
        self.pts = pts                                   # 4 corners: TL, TR, BR, BL of the printed marker
        self.x, self.y = pts.mean(axis=0)
        front = (pts[0] + pts[1]) / 2 - (pts[2] + pts[3]) / 2   # bottom edge -> top edge = the arrow
        self.heading = math.atan2(front[1], front[0])     # image angle (y points down)
        self.size = float(np.linalg.norm(pts[0] - pts[1]))


class Tracker:
    def __init__(self):
        aruco = cv2.aruco
        self.dictionary = aruco.getPredefinedDictionary(aruco.DICT_4X4_50)
        if hasattr(aruco, "ArucoDetector"):              # OpenCV 4.7+
            det = aruco.ArucoDetector(self.dictionary, aruco.DetectorParameters())
            self._detect = det.detectMarkers
        else:                                            # older OpenCV (e.g. Debian's 4.6)
            params = aruco.DetectorParameters_create()
            self._detect = lambda g: aruco.detectMarkers(g, self.dictionary, parameters=params)

    def detect(self, frame):
        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        corners, ids, _ = self._detect(gray)
        found = {}
        if ids is not None:
            for c, i in zip(corners, ids.flatten()):
                found[int(i)] = Pose(c.reshape(4, 2).astype(np.float32))
        return found


# ---------------------------------------------------------------------------
# UDP link to the robot (same protocol as the handheld controllers)
# ---------------------------------------------------------------------------
class RobotLink:
    def __init__(self, ip, dry_run):
        self.addr = (ip, ROBOT_PORT)
        self.dry_run = dry_run
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.seq = int(time.time() * 10) % 1_000_000_000   # fits the robot's 32-bit "long"
        self.last = None
        self.last_t = 0.0
        self.sent_text = "-"

    def _send(self, text):
        self.sent_text = text
        if self.dry_run:
            print("[dry-run]", text)
            return
        try:
            self.sock.sendto(text.encode(), self.addr)
        except OSError as e:          # not on the robot's Wi-Fi yet
            self.sent_text = f"{text}  (send failed: {e.strerror})"

    def ctrl(self, word):
        """One-shot command (wave_left, party, stop ...). Sent 3x with one seq; the robot runs it once."""
        self.seq += 1
        for _ in range(3):
            self._send(f"CTRL {self.seq} {word}")
        if word == "stop":
            self.last = None

    def apply(self, action, now):
        """Called every frame with the brain's wish: a DRIVE gait, or None/'stop'."""
        if action in DRIVE_CMDS:
            if action != self.last or now - self.last_t >= DRIVE_RESEND_S:
                self._send(f"DRIVE {action}")
                self.last_t = now
            self.last = action
        else:
            if self.last in DRIVE_CMDS:
                self.ctrl("stop")      # stop now instead of coasting for 0.9 s
            self.last = None


# ---------------------------------------------------------------------------
# The brain: decides which gait to run
# ---------------------------------------------------------------------------
class Brain:
    def __init__(self, turn_sign):
        self.lock = threading.Lock()
        self.mode = "idle"            # idle | goto | come | follow | calibrate
        self.phase = "turn"           # turn | walk | arrived
        self.target = None            # (x, y) for goto
        self.turn_sign = turn_sign    # +1: spin_right turns clockwise on the screen
        self.status = "Idle. Click the video to send Coconut somewhere."
        self.robot = self.person = None
        self.robot_t = self.person_t = -1e9
        self.action = None
        self.cal = None

    # ---- commands from the dashboard ----
    def start(self, mode, target=None):
        self.mode, self.target, self.phase = mode, target, "turn"
        if mode == "calibrate":
            self.cal = {"t0": time.monotonic(), "acc": 0.0, "last": None, "lost_t": None}
            self.status = "Calibrating: spinning right for a moment..."

    def stop(self, why="Stopped."):
        self.mode, self.phase, self.status = "idle", "turn", why

    # ---- one step per camera frame ----
    def step(self, now, poses):
        if ROBOT_ID in poses:
            self.robot, self.robot_t = poses[ROBOT_ID], now
        if PERSON_ID in poses:
            self.person, self.person_t = poses[PERSON_ID], now
        robot_fresh = now - self.robot_t < LOST_AFTER_S
        person_fresh = now - self.person_t < LOST_AFTER_S

        if self.mode == "calibrate":
            self.action = self._calibrate(now, robot_fresh)
            return self.action
        if self.mode == "idle":
            self.action = None
            return None
        if not robot_fresh:
            self.status = "Can't see the robot marker - waiting..."
            self.action = None
            return None

        # Where are we going?
        if self.mode == "goto":
            target = self.target
        else:
            if self.person is None:
                self.status = "Can't see your marker (ID 1)."
                self.action = None
                return None
            if self.mode == "follow" and not person_fresh:
                self.status = "Lost you - hold your marker up to the camera."
                self.action = None
                return None
            target = (self.person.x, self.person.y)   # "come" keeps going to where it last saw you

        r = self.robot
        dx, dy = target[0] - r.x, target[1] - r.y
        dist = math.hypot(dx, dy)
        arrive = ARRIVE[self.mode] * r.size

        if self.phase == "arrived":                  # only follow mode stays here
            if dist > arrive * FOLLOW_RESUME:
                self.phase = "turn"
            else:
                self.status = "With you. Move away and I will follow."
                self.action = None
                return None

        if dist < arrive:
            if self.mode == "follow":
                self.phase = "arrived"
            else:
                self.stop("Arrived!")
            self.action = None
            return None

        err = wrap(math.atan2(dy, dx) - r.heading)
        if self.phase == "walk" and abs(err) > TURN_START:
            self.phase = "turn"
        elif self.phase == "turn" and abs(err) < TURN_DONE:
            self.phase = "walk"

        if self.phase == "turn":
            self.action = "spin_right" if err * self.turn_sign > 0 else "spin_left"
        else:
            self.action = "cpg_trot"
        self.status = (f"{self.mode}: {self.phase}, {dist / r.size:.1f} marker-widths away, "
                       f"off by {math.degrees(err):+.0f} deg")
        return self.action

    def _calibrate(self, now, robot_fresh):
        """Spin right ~2.5 s and watch which way the marker turns on screen."""
        c = self.cal
        if not robot_fresh:
            c["lost_t"] = c["lost_t"] or now
            if now - c["lost_t"] > 1.0:
                self.stop("Calibration failed: the robot marker must stay in view.")
            return None
        c["lost_t"] = None
        if c["last"] is not None:
            c["acc"] += wrap(self.robot.heading - c["last"])
        c["last"] = self.robot.heading
        if now - c["t0"] < 2.5:
            return "spin_right"
        turned = math.degrees(c["acc"])
        if abs(turned) < 15:
            self.stop(f"Calibration failed: it only turned {turned:+.0f} deg. Is the robot powered / on Wi-Fi?")
        else:
            self.turn_sign = 1 if turned > 0 else -1
            try:
                with open(CAL_FILE, "w") as f:
                    json.dump({"turn_sign": self.turn_sign}, f)
            except OSError:
                pass
            self.stop(f"Calibrated: spin_right turned {turned:+.0f} deg on screen "
                      f"(turn sign {self.turn_sign:+d}). Now click the video!")
        return None

    def to_json(self, link, fps):
        now = time.monotonic()
        return {
            "mode": self.mode, "phase": self.phase, "status": self.status,
            "action": self.action or "-", "sent": link.sent_text,
            "robot_seen": now - self.robot_t < LOST_AFTER_S,
            "person_seen": now - self.person_t < LOST_AFTER_S,
            "turn_sign": self.turn_sign, "fps": round(fps, 1),
            "dry_run": link.dry_run, "robot_ip": link.addr[0],
        }


# ---------------------------------------------------------------------------
# Drawing
# ---------------------------------------------------------------------------
def draw(frame, poses, brain):
    for mid, p in poses.items():
        color = (0, 200, 255) if mid == ROBOT_ID else (255, 120, 0) if mid == PERSON_ID else (128, 128, 128)
        cv2.polylines(frame, [p.pts.astype(np.int32)], True, color, 2)
        if mid == ROBOT_ID:
            tip = (int(p.x + math.cos(p.heading) * p.size * 1.2), int(p.y + math.sin(p.heading) * p.size * 1.2))
            cv2.arrowedLine(frame, (int(p.x), int(p.y)), tip, color, 3, tipLength=0.3)
            cv2.putText(frame, "COCONUT", (int(p.x) - 40, int(p.y - p.size)), cv2.FONT_HERSHEY_SIMPLEX, 0.6, color, 2)
        elif mid == PERSON_ID:
            cv2.putText(frame, "YOU", (int(p.x) - 18, int(p.y - p.size)), cv2.FONT_HERSHEY_SIMPLEX, 0.6, color, 2)
    target = brain.target if brain.mode == "goto" else (
        (brain.person.x, brain.person.y) if brain.mode in ("come", "follow") and brain.person else None)
    if target is not None:
        t = (int(target[0]), int(target[1]))
        cv2.drawMarker(frame, t, (60, 220, 60), cv2.MARKER_CROSS, 28, 3)
        if brain.robot is not None:
            cv2.line(frame, (int(brain.robot.x), int(brain.robot.y)), t, (60, 220, 60), 1)
    cv2.putText(frame, f"{brain.mode} | {brain.action or '-'}", (10, 24),
                cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 255, 255), 2)


# ---------------------------------------------------------------------------
# Dashboard web server
# ---------------------------------------------------------------------------
PAGE = """<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Coconut Brain</title>
<style>
 body{margin:0;background:#111;color:#eee;font:15px system-ui,sans-serif}
 .wrap{max-width:900px;margin:auto;padding:12px 16px}
 h1{font-size:20px;margin:4px 0 10px}
 img{width:100%;border-radius:10px;cursor:crosshair;background:#000;display:block}
 .row{display:flex;flex-wrap:wrap;gap:8px;margin:10px 0}
 button{flex:1 1 120px;padding:12px;border:0;border-radius:8px;background:#333;color:#eee;font-size:15px}
 button.go{background:#2d6a3e} button.stop{background:#8a2b2b}
 #st{background:#1d1d1d;border-radius:8px;padding:10px;white-space:pre-wrap;font-family:ui-monospace,monospace;font-size:13px}
 .dot{display:inline-block;width:10px;height:10px;border-radius:50%;background:#555;margin-right:4px}
 .on{background:#3c3}
</style></head><body><div class="wrap">
<h1>🥥 Coconut Brain</h1>
<img id="v" src="/stream.mjpg" alt="camera">
<div class="row">
 <button class="stop" onclick="cmd({action:'stop'})">■ STOP</button>
 <button class="go" onclick="cmd({action:'come'})">Come to me</button>
 <button class="go" onclick="cmd({action:'follow'})">Follow me</button>
 <button onclick="cmd({action:'calibrate'})">Calibrate turning</button>
</div>
<div class="row">
 <button onclick="cmd({action:'ctrl',word:'wave_left'})">Wave L</button>
 <button onclick="cmd({action:'ctrl',word:'wave_right'})">Wave R</button>
 <button onclick="cmd({action:'ctrl',word:'party'})">Party</button>
</div>
<div id="st">connecting...</div>
<p style="color:#888">Click anywhere on the video to send Coconut there.</p>
</div><script>
function cmd(o){fetch('/api/cmd',{method:'POST',body:JSON.stringify(o)})}
const v=document.getElementById('v');
v.addEventListener('click',e=>{const r=v.getBoundingClientRect();
 cmd({action:'goto',x:(e.clientX-r.left)*v.naturalWidth/r.width,y:(e.clientY-r.top)*v.naturalHeight/r.height})});
const dot=b=>'<span class="dot'+(b?' on':'')+'"></span>';
setInterval(()=>fetch('/api/state').then(r=>r.json()).then(s=>{
 document.getElementById('st').innerHTML=dot(s.robot_seen)+'robot  '+dot(s.person_seen)+'you   '+s.fps+' fps'+
 (s.dry_run?'   DRY RUN':'')+'\\n'+s.status+'\\nmode '+s.mode+' | doing '+s.action+' | turn sign '+s.turn_sign+
 '\\nlast packet: '+s.sent;}).catch(()=>{}),300);
</script></body></html>"""


class Shared:
    def __init__(self):
        self.cond = threading.Condition()
        self.jpeg = None
        self.fps = 0.0


def make_handler(shared, brain, link):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *a):
            pass

        def _send(self, code, body, ctype):
            self.send_response(code)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            if self.path == "/":
                self._send(200, PAGE.encode(), "text/html; charset=utf-8")
            elif self.path == "/api/state":
                with brain.lock:
                    body = json.dumps(brain.to_json(link, shared.fps)).encode()
                self._send(200, body, "application/json")
            elif self.path.startswith("/stream.mjpg"):
                self.send_response(200)
                self.send_header("Content-Type", "multipart/x-mixed-replace; boundary=frame")
                self.end_headers()
                try:
                    while True:
                        with shared.cond:
                            shared.cond.wait(timeout=1.0)
                            jpg = shared.jpeg
                        if jpg is None:
                            continue
                        self.wfile.write(b"--frame\r\nContent-Type: image/jpeg\r\nContent-Length: "
                                         + str(len(jpg)).encode() + b"\r\n\r\n" + jpg + b"\r\n")
                except (BrokenPipeError, ConnectionResetError):
                    pass
            else:
                self._send(404, b"not found", "text/plain")

        def do_POST(self):
            if self.path != "/api/cmd":
                return self._send(404, b"not found", "text/plain")
            try:
                n = int(self.headers.get("Content-Length", 0))
                o = json.loads(self.rfile.read(n) or b"{}")
            except (ValueError, json.JSONDecodeError):
                return self._send(400, b"bad json", "text/plain")
            a = o.get("action")
            with brain.lock:
                if a == "stop":
                    brain.stop()
                    link.ctrl("stop")
                elif a == "goto":
                    brain.start("goto", (float(o["x"]), float(o["y"])))
                elif a in ("come", "follow", "calibrate"):
                    brain.start(a)
                elif a == "ctrl" and str(o.get("word", "")).replace("_", "").isalnum():
                    brain.stop(f"Sent {o['word']}.")
                    link.ctrl(o["word"])
            self._send(200, b"ok", "text/plain")

    return Handler


def open_camera(src, width, height):
    cap = cv2.VideoCapture(int(src) if str(src).isdigit() else src)
    cap.set(cv2.CAP_PROP_FRAME_WIDTH, width)
    cap.set(cv2.CAP_PROP_FRAME_HEIGHT, height)
    return cap


def local_ips():
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("192.168.4.1", 80))   # no packet is sent; just picks the outgoing interface
        return s.getsockname()[0]
    except OSError:
        return "<this-board-ip>"


def main():
    ap = argparse.ArgumentParser(description="Coconut camera brain")
    ap.add_argument("--camera", default="0", help="camera index, video file or stream URL")
    ap.add_argument("--robot-ip", default="192.168.4.1", help="robot address (its own Wi-Fi = 192.168.4.1)")
    ap.add_argument("--port", type=int, default=8080, help="dashboard port")
    ap.add_argument("--width", type=int, default=640)
    ap.add_argument("--height", type=int, default=480)
    ap.add_argument("--dry-run", action="store_true", help="do not send anything to the robot")
    args = ap.parse_args()

    turn_sign = 1
    try:
        with open(CAL_FILE) as f:
            turn_sign = int(json.load(f)["turn_sign"])
    except (OSError, ValueError, KeyError):
        pass

    cap = open_camera(args.camera, args.width, args.height)
    if not cap.isOpened():
        raise SystemExit(f"Could not open camera {args.camera!r}. Try --camera 1, or check `ls /dev/video*`.")

    tracker, brain, link, shared = Tracker(), Brain(turn_sign), RobotLink(args.robot_ip, args.dry_run), Shared()
    server = ThreadingHTTPServer(("0.0.0.0", args.port), make_handler(shared, brain, link))
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()
    print(f"Dashboard: http://{local_ips()}:{args.port}   (robot {args.robot_ip}, "
          f"{'DRY RUN' if args.dry_run else 'live'}, turn sign {turn_sign:+d})")

    fails, t_last = 0, time.monotonic()
    try:
        while True:
            ok, frame = cap.read()
            if not ok:
                fails += 1
                if fails > 50:
                    print("Camera stopped giving frames, reopening...")
                    cap.release()
                    cap = open_camera(args.camera, args.width, args.height)
                    fails = 0
                time.sleep(0.02)
                continue
            fails = 0
            now = time.monotonic()
            poses = tracker.detect(frame)
            with brain.lock:
                action = brain.step(now, poses)
                link.apply(action, now)
                draw(frame, poses, brain)
            ok, jpg = cv2.imencode(".jpg", frame, [cv2.IMWRITE_JPEG_QUALITY, 70])
            dt = now - t_last
            t_last = now
            if dt > 0:
                shared.fps = 0.9 * shared.fps + 0.1 * (1.0 / dt)
            if ok:
                with shared.cond:
                    shared.jpeg = jpg.tobytes()
                    shared.cond.notify_all()
    except KeyboardInterrupt:
        pass
    finally:
        link.ctrl("stop")
        cap.release()
        server.shutdown()
        print("\nStopped.")


if __name__ == "__main__":
    main()

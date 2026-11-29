#!/usr/bin/env python3
"""Coconut on Meta Ray-Ban Display glasses - the laptop side.

    glasses web app -> internet -> THIS PROGRAM -> USB -> controller -> Wi-Fi -> robot
    friends' phones -> internet -> THIS PROGRAM  (crowd mode: they vote for the next move)

Run it with the controller plugged in:

    python3 extras/glasses/relay.py

It serves three pages and opens a public HTTPS address for them with cloudflared:
    index.html   the app on the glasses (menu, drive, head tilt, games)   /<KEY>/
    host.html    big screen for the laptop: QR code + live votes          /<KEY>/host
    join.html    what friends see on their phone after scanning the QR    /j/<JOIN KEY>/

Moves go to the controller as "FX bot <move>" / "FX lean <pitch> <roll>"
(see src/controller_atech/arcade.h). The glasses address holds a secret key; the
join address has its own key and can ONLY vote for the safe moves in CROWD_MOVES.

Only one program can use the controller's USB port: close the PlatformIO serial
monitor and the Coconut Chaos tab first. Standard library only.
"""
import argparse
import glob
import json
import os
import random
import re
import secrets
import select
import shutil
import subprocess
import tempfile
import threading
import time
import atexit
import urllib.parse
import urllib.request
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))

# Moves the glasses may ask for. A new robot command must be added here.
ALLOWED = {"wave_left", "wave_right", "dance", "party", "forward", "backward", "left", "right",
           "wiggle", "rest", "stand", "stop", "bow", "shrug", "bounce", "moonwalk", "boxing", "dead"}

# Moves friends can vote for (command, label). No walking: the robot may be on a table.
CROWD_MOVES = [("wave_left", "Wave"), ("dance", "Dance"), ("party", "Party"), ("wiggle", "Wiggle"),
               ("bow", "Bow"), ("boxing", "Boxing"), ("moonwalk", "Moonwalk"), ("dead", "Play dead")]
CROWD_ROUND_S = 7.0                    # one vote round; the winner is done at the end of it

KEY = secrets.token_urlsafe(6)         # glasses + host page
JOIN = secrets.token_urlsafe(4)        # friends' phones
public_url = None                      # https://....trycloudflare.com once the tunnel is up
qr_path = None                         # PNG of the join address


class Controller:
    """The Atech controller on USB serial. Keeps it in ARCADE mode and knows if the robot is linked."""

    def __init__(self, port):
        self.wanted_port = port
        self.fd = None
        self.lock = threading.Lock()
        self.last_pad = 0.0             # when the controller last answered
        self.robot = False              # controller says it is linked to the robot
        self.lean = (0, 0)              # body lean asked for by the glasses (pitch, roll)
        self.lean_until = 0.0           # keep streaming it until then
        threading.Thread(target=self._loop, daemon=True).start()

    def connected(self):
        return self.fd is not None and time.time() - self.last_pad < 3

    def ready(self):
        return self.connected() and self.robot

    def _open(self):
        ports = [self.wanted_port] if self.wanted_port else sorted(glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/ttyACM*"))
        for p in ports:
            try:
                fd = os.open(p, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
                try:
                    import termios
                    import tty
                    tty.setraw(fd)
                    attrs = termios.tcgetattr(fd)
                    attrs[2] |= termios.CLOCAL | termios.CREAD
                    termios.tcsetattr(fd, termios.TCSANOW, attrs)
                except Exception:
                    pass                # not a real serial port (tests): raw mode is not needed
                print(f"[usb] opened {p}")
                return fd
            except OSError as e:
                if e.errno == 16:
                    print(f"[usb] {p} is busy - close the PlatformIO monitor / the game tab")
        return None

    def write(self, line):
        with self.lock:
            if self.fd is None:
                return False
            try:
                os.write(self.fd, (line + "\n").encode())
                return True
            except OSError:
                return False

    def bot(self, cmd, who="glasses"):
        """Robot does a move. Returns (ok, why)."""
        if not self.connected():
            return False, "controller not plugged in"
        if not self.robot:
            return False, "robot is off"
        self.lean_until = 0.0
        ok = self.write(f"FX bot {cmd}")
        self.write(f"FX txt {who.upper()[:8]}|{cmd[:17]}|")
        self.write("FX led 5ef0ff 250")
        print(f"[{who}] {cmd}")
        return ok, "" if ok else "usb write failed"

    def set_lean(self, pitch, roll):
        self.lean = (max(-35, min(35, int(pitch))), max(-35, min(35, int(roll))))
        self.lean_until = time.time() + 0.9      # the glasses refresh it ~5x per second

    def _loop(self):
        buf, last_hi, last_lean = b"", 0.0, 0.0
        while True:
            if self.fd is None:
                fd = self._open()
                if fd is None:
                    time.sleep(2)
                    continue
                with self.lock:
                    self.fd = fd
                buf = b""
            try:
                now = time.time()
                if now - last_hi > 0.7:
                    last_hi = now
                    os.write(self.fd, b"FX hi\n")
                if now < self.lean_until and now - last_lean > 0.08:   # the robot needs a steady stream to keep leaning
                    last_lean = now
                    os.write(self.fd, f"FX lean {self.lean[0]} {self.lean[1]}\n".encode())
                ready, _, _ = select.select([self.fd], [], [], 0.04)
                if not ready:
                    continue
                data = os.read(self.fd, 4096)
                if not data:
                    raise OSError("closed")
            except BlockingIOError:
                continue
            except OSError:
                print("[usb] controller unplugged")
                with self.lock:
                    try:
                        os.close(self.fd)
                    except OSError:
                        pass
                    self.fd = None
                self.robot = False
                time.sleep(1)
                continue
            buf = (buf + data)[-4000:]
            while b"\n" in buf:
                raw, buf = buf.split(b"\n", 1)
                line = raw.decode(errors="ignore").strip()
                if line.startswith("PAD "):
                    parts = line.split()
                    if len(parts) >= 8:
                        if time.time() - self.last_pad > 3:
                            print("[usb] controller is answering")
                        self.last_pad = time.time()
                        self.robot = parts[7] == "1"
                elif line.startswith("[Cmd]"):
                    print("[controller]", line)


class Crowd:
    """Friends vote on their phones; every CROWD_ROUND_S the most wanted move is done."""

    def __init__(self):
        self.on = False
        self.lock = threading.Lock()
        self.votes = {}                 # phone id -> move
        self.seen = {}                  # phone id -> last time it asked
        self.round_end = 0.0
        self.last = ""                  # label of the last winner
        self.last_at = 0.0
        self.labels = dict(CROWD_MOVES)
        threading.Thread(target=self._loop, daemon=True).start()

    def set(self, on):
        with self.lock:
            self.on = on
            self.votes.clear()
            self.round_end = time.time() + CROWD_ROUND_S
        print(f"[crowd] {'ON - friends can vote' if on else 'off'}")

    def vote(self, who, move):
        if move not in self.labels:
            return False
        with self.lock:
            if not self.on or (who not in self.votes and len(self.votes) >= 500):
                return False
            self.votes[who] = move
        return True

    def state(self, who=None):
        now = time.time()
        with self.lock:
            if who:
                if len(self.seen) < 1000 or who in self.seen:
                    self.seen[who] = now
            counts = {}
            for m in self.votes.values():
                counts[m] = counts.get(m, 0) + 1
            return dict(on=self.on, people=sum(1 for t in self.seen.values() if now - t < 10),
                        votes=counts, left=max(0.0, round(self.round_end - now, 1)) if self.on else 0,
                        last=self.last if now - self.last_at < 60 else "", mine=self.votes.get(who, "") if who else "")

    def _loop(self):
        while True:
            time.sleep(0.2)
            with self.lock:
                if not self.on or time.time() < self.round_end:
                    continue
                counts = {}
                for m in self.votes.values():
                    counts[m] = counts.get(m, 0) + 1
                self.votes.clear()
                self.round_end = time.time() + CROWD_ROUND_S
                for k in [k for k, t in self.seen.items() if time.time() - t > 120]:
                    del self.seen[k]
            if counts:
                top = max(counts.values())
                move = random.choice([m for m, n in counts.items() if n == top])
                ok, _ = ctl.bot(move, "crowd")
                if ok:
                    self.last, self.last_at = self.labels[move], time.time()


ctl = None
crowd = None


def join_url():
    return f"{public_url}/j/{JOIN}/" if public_url else None


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def _send(self, code, body, ctype):
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def _json(self, code, obj):
        self._send(code, json.dumps(obj).encode(), "application/json")

    def _file(self, name):
        with open(os.path.join(HERE, name), "rb") as f:
            self._send(200, f.read(), "text/html; charset=utf-8")

    def _state(self, **extra):
        return dict(controller=ctl.connected(), robot=ctl.ready(), **extra)

    def _route(self):
        """/<KEY>/<what> -> ("app", what)   /j/<JOIN>/<what> -> ("join", what)   else (None, "")."""
        parts = self.path.split("?")[0].strip("/").split("/")
        if parts and secrets.compare_digest(parts[0], KEY):
            return "app", parts[1] if len(parts) > 1 else ""
        if len(parts) >= 2 and parts[0] == "j" and secrets.compare_digest(parts[1], JOIN):
            return "join", parts[2] if len(parts) > 2 else ""
        return None, ""

    def _query(self, name):
        q = urllib.parse.parse_qs(self.path.split("?", 1)[1]) if "?" in self.path else {}
        return re.sub(r"[^A-Za-z0-9]", "", q.get(name, [""])[0])[:16]

    def _body(self, limit=60):
        n = min(int(self.headers.get("Content-Length", "0") or 0), limit)
        return self.rfile.read(n).decode(errors="ignore").strip()

    def _slash(self, base):
        """/KEY -> /KEY/ so the page's relative links work. True if it redirected."""
        if self.path.split("?")[0].endswith("/"):
            return False
        self.send_response(302)
        self.send_header("Location", base)
        self.send_header("Content-Length", "0")
        self.end_headers()
        return True

    def do_GET(self):
        area, what = self._route()
        if area == "app":
            if what == "":
                if not self._slash(f"/{KEY}/"):
                    self._file("index.html")
            elif what == "state":
                self._json(200, self._state(ok=True, crowd=crowd.state(), labels=crowd.labels))
            elif what == "host":
                self._file("host.html")
            elif what == "hoststate":
                self._json(200, self._state(crowd=crowd.state(), moves=CROWD_MOVES, join=join_url(), qr=qr_path is not None))
            elif what == "qr.png" and qr_path:
                with open(qr_path, "rb") as f:
                    self._send(200, f.read(), "image/png")
            elif what == "install":                                  # open this on the iPhone and tap the button
                host = self.headers.get("X-Forwarded-Host") or self.headers.get("Host", "")
                link = install_link(f"https://{host}/{KEY}/")
                self._send(200, f"""<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Add Coconut</title><body style="font-family:system-ui;background:#111;color:#fff;text-align:center;padding:12vh 6vw">
<h1>Coconut on your glasses</h1><p>Developer Mode must be on in the Meta AI app.</p>
<p><a href="{link}" style="display:inline-block;background:#5ef0ff;color:#000;font-weight:800;font-size:1.3em;padding:18px 26px;border-radius:16px;text-decoration:none">Add Coconut to my glasses</a></p>
</body>""".encode(), "text/html; charset=utf-8")
            else:
                self.send_error(404)
        elif area == "join":
            if what == "":
                if not self._slash(f"/j/{JOIN}/"):
                    self._file("join.html")
            elif what == "state":
                self._json(200, dict(robot=ctl.ready(), moves=CROWD_MOVES, round=CROWD_ROUND_S, **crowd.state(self._query("id") or None)))
            else:
                self.send_error(404)
        else:
            self._json(403, dict(ok=False, why="wrong key"))

    def do_POST(self):
        area, what = self._route()
        text = self._body()
        if area == "app" and what == "cmd":
            if text not in ALLOWED:
                return self._json(400, self._state(ok=False, why="unknown move"))
            ok, why = ctl.bot(text)
            self._json(200, self._state(ok=ok, why=why))
        elif area == "app" and what == "lean":
            try:
                p, r = (int(float(v)) for v in text.split()[:2])
            except ValueError:
                return self._json(400, dict(ok=False, why="bad lean"))
            if ctl.ready():
                ctl.set_lean(p, r)
            self._json(200, self._state(ok=ctl.ready()))
        elif area == "app" and what == "crowd":
            crowd.set(text == "on")
            self._json(200, self._state(ok=True, crowd=crowd.state()))
        elif area == "join" and what == "vote":
            who, _, move = text.partition(" ")
            who = re.sub(r"[^A-Za-z0-9]", "", who)[:16]
            ok = bool(who) and crowd.vote(who, move)
            self._json(200, dict(ok=ok, **crowd.state(who or None)))
        elif area is None:
            self._json(403, dict(ok=False, why="wrong key"))
        else:
            self.send_error(404)


def install_link(app_url):
    """Meta's install link: opening it on the phone adds the web app to the glasses (needs Developer Mode)."""
    return "fb-viewapp://web_app_deep_link?appName=Coconut&appUrl=" + urllib.parse.quote(app_url, safe="")


def make_qr(text):
    """QR code PNG of the join address, drawn by macOS (qr.swift). Takes a few seconds the first time."""
    global qr_path
    if not shutil.which("swift"):
        return
    out = os.path.join(tempfile.gettempdir(), f"coconut_join_{JOIN}.png")
    try:
        r = subprocess.run(["swift", os.path.join(HERE, "qr.swift"), text, out], capture_output=True, text=True, timeout=90)
        if r.returncode == 0 and r.stdout.strip() == text:
            qr_path = out
            print("[crowd] QR code ready on the host page")
        else:
            print("[crowd] no QR code (the host page shows the address as text instead)")
    except Exception:
        print("[crowd] no QR code (the host page shows the address as text instead)")


tunnel_proc = None


def stop_tunnel():
    global tunnel_proc
    if tunnel_proc and tunnel_proc.poll() is None:
        tunnel_proc.terminate()
    tunnel_proc = None


atexit.register(stop_tunnel)


def answers(url, seconds):
    """True once the public address really reaches this program (a new address needs a few seconds)."""
    end = time.time() + seconds
    while time.time() < end:
        try:
            with urllib.request.urlopen(url, timeout=5) as r:
                if r.status == 200:
                    return True
        except Exception:
            pass
        time.sleep(1.5)
    return False


def open_tunnel(port, protocol):
    """Start cloudflared. Returns (address or None, its last log lines)."""
    global tunnel_proc
    exe = shutil.which("cloudflared")
    cmd = [exe, "tunnel", "--url", f"http://localhost:{port}", "--no-autoupdate"]
    if protocol:
        cmd += ["--protocol", protocol]
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    tunnel_proc = proc
    found, log = {}, []

    def reader():
        for line in proc.stdout:
            log.append(line.rstrip())
            del log[:-12]
            m = re.search(r"https://[a-z0-9-]+\.trycloudflare\.com", line)
            if m and "url" not in found:
                found["url"] = m.group(0)

    threading.Thread(target=reader, daemon=True).start()
    for _ in range(60):
        if "url" in found or proc.poll() is not None:
            break
        time.sleep(0.5)
    return found.get("url"), log


def start_tunnel(port):
    """Public HTTPS address for the pages (the glasses only load https). Returns the address or None.

    The address is only returned after it has been checked from this laptop. Some Wi-Fi networks
    block cloudflared's normal connection (QUIC); then it is tried again over plain HTTPS (http2).
    """
    if not shutil.which("cloudflared"):
        print("[tunnel] cloudflared is not installed:  brew install cloudflared")
        return None
    log = []
    for protocol in (None, "http2"):
        if protocol:
            print("[tunnel] the address did not answer - trying the other connection type (http2)...")
        url, log = open_tunnel(port, protocol)
        if url and answers(f"{url}/{KEY}/state", 40):
            return url
        stop_tunnel()
    print("[tunnel] could not get a working public address. What cloudflared said last:")
    for line in log[-6:]:
        print("   ", line[-150:])
    print("[tunnel] Try a phone hotspot: some Wi-Fi networks block tunnels completely.")
    return None


def main():
    global ctl, crowd, KEY, JOIN, public_url
    ap = argparse.ArgumentParser(description="Coconut glasses relay")
    ap.add_argument("--port", help="controller serial port (default: first /dev/cu.usbmodem*)")
    ap.add_argument("--http", type=int, default=8140, help="local web port (default 8140)")
    ap.add_argument("--key", help="use this secret key instead of a random one")
    ap.add_argument("--join-key", help="use this join key instead of a random one")
    ap.add_argument("--no-tunnel", action="store_true", help="laptop only, no public address")
    ap.add_argument("--no-open", action="store_true", help="do not open the host page in the browser")
    args = ap.parse_args()
    KEY = args.key or KEY
    JOIN = args.join_key or JOIN

    ctl = Controller(args.port)
    crowd = Crowd()
    server = ThreadingHTTPServer(("127.0.0.1", args.http), Handler)
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()
    local = f"http://localhost:{args.http}"
    print(f"Glasses app on this laptop (arrows + Enter):  {local}/{KEY}/")
    print(f"Big screen for the room (QR + votes):         {local}/{KEY}/host")

    if not args.no_tunnel:
        print("[tunnel] opening a public address...")
        url = start_tunnel(args.http)
        if url:
            public_url = url
            full = f"{url}/{KEY}/"
            link = install_link(full)
            print("\n  FIRST turn on Developer Mode: Meta AI app > Settings > App Info > tap the App version 5 times.\n")
            print("  THEN add Coconut to the glasses, any ONE of these:")
            print("   a) On the iPhone, paste this into Safari's address bar and go (it is copied now:")
            print("      copy on the Mac, paste on the iPhone works with the same Apple ID):\n")
            print(f"        {link}\n")
            print("   b) On the iPhone, open this page and tap the button:\n")
            print(f"        {full}install\n")
            print("   c) If the Meta AI app shows 'Add a web app' (Devices > glasses > App connections,")
            print("      at the very bottom), enter this address there:\n")
            print(f"        {full}\n")
            print(f"  Friends join the crowd vote at:  {join_url()}")
            print("  (the QR code for it is on the big-screen page)\n")
            if shutil.which("pbcopy"):
                subprocess.run(["pbcopy"], input=link, text=True)
            print("  The addresses were checked and work. They change every time this program starts,")
            print("  and stop working when it stops.\n")
            threading.Thread(target=make_qr, args=(join_url(),), daemon=True).start()
        else:
            print("[tunnel] The laptop links above still work.")
    if not args.no_open:
        webbrowser.open(f"{local}/{KEY}/host")
    print("Ctrl+C to stop.")
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        print("\nbye")


if __name__ == "__main__":
    main()

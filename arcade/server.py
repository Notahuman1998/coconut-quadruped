#!/usr/bin/env python3
"""Coconut Chaos - wireless link between the game page and the controller.

You only need this to play WITHOUT the USB cable. With the cable, just open
index.html in Chrome and press "Connect controller (USB)".

    1. Turn the robot on and join its Wi-Fi (Coconut_Controller) on this laptop.
    2. python3 arcade/server.py
    3. The game opens in the browser. The controller switches to ARCADE by itself.

What it does: the controller sends "PAD ..." lines over UDP (port 4211) and this
program passes them to the page; the page's "FX ..." lines go the other way.
Uses only the Python standard library. Protocol: src/controller_atech/arcade.h
"""
import argparse
import os
import queue
import socket
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

PAD_PORT = 4211                       # ARCADE_UDP_PORT in arcade.h
HERE = os.path.dirname(os.path.abspath(__file__))

udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
udp.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
udp.bind(("", 0))
udp.settimeout(1.0)

clients = []                          # one queue per open game page
clients_lock = threading.Lock()
controller = None                     # (ip, port) of the controller, learned from its first PAD line
fixed_controller = None               # set with --controller
last_pad = 0.0


def send_to_controller(text):
    """To the controller if we know where it is, otherwise to everyone on the robot's Wi-Fi."""
    data = text.encode()
    targets = []
    if fixed_controller:
        targets.append((fixed_controller, PAD_PORT))
    elif controller and time.time() - last_pad < 3:
        targets.append(controller)
    else:
        targets += [("255.255.255.255", PAD_PORT), ("192.168.4.255", PAD_PORT)]
    for t in targets:
        try:
            udp.sendto(data, t)
        except OSError:
            pass                      # not on the robot's Wi-Fi (yet)


def udp_loop():
    global controller, last_pad
    announced = False
    while True:
        try:
            data, addr = udp.recvfrom(256)
        except socket.timeout:
            if announced and time.time() - last_pad > 3:
                print("[link] controller went quiet")
                announced = False
            continue
        except OSError:
            time.sleep(0.5)
            continue
        line = data.decode(errors="ignore").strip()
        if not line.startswith("PAD "):
            continue
        controller, last_pad = addr, time.time()
        if not announced:
            print(f"[link] controller found at {addr[0]}")
            announced = True
        with clients_lock:
            for q in clients:
                try:
                    q.put_nowait(line)
                except queue.Full:
                    pass              # that page is not reading: drop, never lag


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *args):
        pass

    def do_GET(self):
        path = self.path.split("?")[0]
        if path in ("/", "/index.html"):
            with open(os.path.join(HERE, "index.html"), "rb") as f:
                body = f.read()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)
        elif path == "/pad":            # endless stream of PAD lines (Server-Sent Events)
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Connection", "close")
            self.end_headers()
            q = queue.Queue(maxsize=50)
            with clients_lock:
                clients.append(q)
            try:
                while True:
                    try:
                        line = q.get(timeout=1.0)
                        self.wfile.write(f"data: {line}\n\n".encode())
                    except queue.Empty:
                        self.wfile.write(b": waiting\n\n")
                    self.wfile.flush()
            except OSError:
                pass                  # page closed
            finally:
                with clients_lock:
                    clients.remove(q)
                self.close_connection = True
        else:
            self.send_error(404)

    def do_POST(self):
        n = min(int(self.headers.get("Content-Length", "0") or 0), 200)
        text = self.rfile.read(n).decode(errors="ignore").strip()
        if self.path == "/fx" and text.startswith("FX ") and "\n" not in text:
            send_to_controller(text)
        self.send_response(204)
        self.send_header("Content-Length", "0")
        self.end_headers()


def main():
    global fixed_controller
    ap = argparse.ArgumentParser(description="Coconut Chaos wireless link")
    ap.add_argument("--port", type=int, default=8137, help="web page port (default 8137)")
    ap.add_argument("--controller", help="controller IP, if it is not found by itself (shown on the robot's Wi-Fi as 192.168.4.x)")
    ap.add_argument("--no-open", action="store_true", help="do not open the browser")
    args = ap.parse_args()
    fixed_controller = args.controller

    threading.Thread(target=udp_loop, daemon=True).start()
    server = ThreadingHTTPServer(("127.0.0.1", args.port), Handler)
    server.daemon_threads = True
    url = f"http://localhost:{args.port}"
    print(f"Coconut Chaos: {url}")
    print("Wireless play: this laptop must be on the robot's Wi-Fi (Coconut_Controller).")
    print("Ctrl+C to stop.")
    if not args.no_open:
        threading.Timer(0.5, lambda: webbrowser.open(url)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nbye")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Lets the garland dance to the music in the room.

    python3 tools/music/music.py [address of the garland]

Opens a page in the browser. The page listens to the microphone of this computer
and works out how loud 16 bands of sound are; this program passes those 16 numbers
on to the garland, because a browser cannot send UDP. The sound itself is neither
stored nor sent anywhere. Stop with Ctrl+C. Needs Python 3.8 and nothing else.
"""
import argparse
import json
import os
import shutil
import socket
import subprocess
import sys
import threading
import urllib.error
import urllib.parse
import urllib.request
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

NAMES = ["girlyanda32.local", "girlyanda.local"]  # DEVICE_HOSTNAME in src/config.h
SOUND_PORT = 2812  # music::PORT
LEVELS = 18  # beats, volume and 16 bands: the packet of src/music.h without its head
PAGE = Path(__file__).with_name("index.html")


class Garland:
    """The board: settings over HTTP, sound over UDP."""

    def __init__(self, addresses):
        self.addresses = addresses
        self.name = self.ip = None
        self.port = 80
        self.sound = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.lock = threading.Lock()

    def find(self):
        for address in self.addresses:
            host, _, port = address.partition(":")
            try:
                # Looked up once: a .local name can take seconds.
                self.ip = socket.getaddrinfo(host, None, socket.AF_INET)[0][4][0]
                self.port, self.name = int(port or 80), address
                return self.ask()
            except (OSError, ValueError):
                self.ip = None
        return None

    def ask(self, fields=None):
        body = urllib.parse.urlencode(fields).encode() if fields else None
        with urllib.request.urlopen(f"http://{self.ip}:{self.port}/api/state", body, timeout=4) as answer:
            return json.load(answer)

    def state(self, fields=None):
        with self.lock:
            try:
                state = self.ask(fields) if self.ip else self.find()
            except urllib.error.HTTPError:
                raise
            except (OSError, ValueError):
                self.ip = state = None  # may have a new address: look again next time
        if not state:
            return {"found": False, "address": self.addresses[0]}
        return {"found": True, "address": self.name, "on": state["on"], "mode": state["mode"],
                "version": state["version"], "music": state.get("music")}

    def play(self, levels):
        if self.ip:
            self.sound.sendto(b"GM\x01" + levels, (self.ip, SOUND_PORT))


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    garland = None
    listener = None  # the page that listens; two at once would mix up the beats

    def log_message(self, *args):
        pass

    def answer(self, code, body=b"", kind="application/json"):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def is_own_page(self):
        # Other sites open in the same browser must not play with the garland: they can
        # neither set this header nor call themselves localhost.
        host = self.headers.get("Host", "").rsplit(":", 1)[0]
        return host in ("localhost", "127.0.0.1") and (self.command == "GET" or self.headers.get("X-Garland"))

    def do_GET(self):
        if not self.is_own_page():
            return self.answer(403)
        if self.path == "/":
            return self.answer(200, PAGE.read_bytes(), "text/html; charset=utf-8")
        if self.path == "/state":
            return self.answer(200, json.dumps(self.garland.state()).encode())
        self.answer(404)

    def do_POST(self):
        size = int(self.headers.get("Content-Length") or 0)
        if size > 100:
            self.close_connection = True
            return self.answer(413)
        body = self.rfile.read(size)
        if not self.is_own_page():
            return self.answer(403)
        page = self.headers["X-Garland"]
        if self.path == "/listen":
            Handler.listener = page  # the latest one wins
            return self.answer(204)
        if self.path == "/levels" and size == LEVELS:
            if Handler.listener not in (None, page):
                return self.answer(409)
            try:
                self.garland.play(body)
            except OSError:
                pass  # the network is away for a moment; the next one is 20 ms off
            return self.answer(204)
        if self.path == "/effect" and body.isdigit():
            try:
                return self.answer(200, json.dumps(self.garland.state({"mode": int(body), "on": 1})).encode())
            except urllib.error.HTTPError as error:
                return self.answer(error.code)
        self.answer(404)


def main():
    options = argparse.ArgumentParser(description="Lets the garland dance to the music in the room.")
    options.add_argument("address", nargs="?", help=f"address of the garland, for example 192.168.0.50; by default {' or '.join(NAMES)}")
    options.add_argument("--port", type=int, default=8290, help="port of the page on this computer (8290)")
    options.add_argument("--no-browser", action="store_true", help="only print the address of the page")
    options = options.parse_args()

    Handler.garland = Garland([options.address] if options.address else NAMES)
    print("Looking for the garland...", flush=True)
    state = Handler.garland.state()
    if not state["found"]:
        print(f"No answer from {state['address']} yet, I keep trying. Is it on, and is this the same Wi-Fi?")
    elif state["music"] is None:
        print(f"The garland runs version {state['version']}. Music needs 2.7: tools/update.sh {state['address']}")
    else:
        print(f"Found it: {state['address']}, version {state['version']}")

    try:
        server = ThreadingHTTPServer(("127.0.0.1", options.port), Handler)
    except OSError:
        sys.exit(f"Port {options.port} is taken. Is this program running already? Otherwise try --port {options.port + 1}")
    server.daemon_threads = True
    page = f"http://localhost:{options.port}/"  # browsers give the microphone to localhost only
    print(f"Open {page} and press Listen. Ctrl+C stops it.", flush=True)
    if shutil.which("caffeinate"):
        subprocess.Popen(["caffeinate", "-i", "-w", str(os.getpid())])  # a sleeping Mac is deaf; ends with this program
    if not options.no_browser:
        threading.Timer(0.3, webbrowser.open, [page]).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nBye")


if __name__ == "__main__":
    main()

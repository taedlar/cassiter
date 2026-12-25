"""Run the local Saltwake web client and Mudmux server together."""
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import signal
import subprocess
import sys

root = Path(__file__).resolve().parent
game = root / "build" / "cassiter"
if not game.is_file():
    sys.exit("Build first with cmake -S . -B build && cmake --build build")

handler = partial(SimpleHTTPRequestHandler, directory=str(root / "web"))
with ThreadingHTTPServer(("127.0.0.1", 8080), handler) as http:
    http.timeout = 0.5
    with subprocess.Popen([game], cwd=root, start_new_session=True) as server:
        try:
            print("Browser tabs: http://127.0.0.1:8080/\nTerminal only: nc 127.0.0.1 4000", flush=True)
            while server.poll() is None:
                http.handle_request()
            sys.exit(server.returncode)
        except KeyboardInterrupt:
            server.send_signal(signal.SIGINT)

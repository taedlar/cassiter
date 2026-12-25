"""Play through a newly built server without touching local characters."""
from pathlib import Path
import signal
import socket
import subprocess
import sys
import tempfile
import time


def available_ports():
    # Mudmux opens consecutive TCP and WebSocket ports.
    for _ in range(20):
        with socket.socket() as first, socket.socket() as second:
            first.bind(("127.0.0.1", 0))
            port = first.getsockname()[1]
            if port == 65535:
                continue
            try:
                second.bind(("127.0.0.1", port + 1))
            except OSError:
                continue
            return port
    raise RuntimeError("Could not find two consecutive free loopback ports")


def wait_for_server(server, port):
    for _ in range(100):
        if server.poll() is not None:
            raise RuntimeError(f"Server exited during startup with status {server.returncode}")
        try:
            with socket.create_connection(("127.0.0.1", port), timeout=1) as client:
                if client.recv(1024):
                    return
        except ConnectionRefusedError:
            pass
        time.sleep(0.05)
    raise TimeoutError("No greeting from the game server")


root = Path(__file__).resolve().parents[1]
game = Path(sys.argv[1]).resolve()
port = available_ports()
with tempfile.TemporaryDirectory(prefix="cassiter-test-") as tmp:
    (Path(tmp) / "mudlib").symlink_to(root / "mudlib")
    with subprocess.Popen([game, str(port)], cwd=tmp) as server:
        try:
            wait_for_server(server, port)
            subprocess.run(["node", root / "tests/play.mjs", str(port), "--save"],
                           check=True, timeout=30)
        finally:
            server.send_signal(signal.SIGINT)
            try:
                server.wait(timeout=5)
            except subprocess.TimeoutExpired:
                server.kill()
                raise
        if server.returncode:
            raise RuntimeError(f"Server exited with status {server.returncode}")

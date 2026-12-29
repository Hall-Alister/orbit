#!/usr/bin/env python3
"""Exercise the Qt WebAssembly application with real browser key events.

This script uses the Chrome DevTools Protocol through a minimal standard-library
WebSocket client, so CI needs no extra Python packages. It launches headless
Chrome against a served Qt WebAssembly build, waits for the Qt Canvas to load,
then drives the keyboard-only flight controls and compares rendered screenshots.
It checks user-visible changes for deploy, sustained motion, pause stability,
plan selection, commit, progress, abort, and stow.

It is an interaction smoke test, not a substitute for visual review or
device-level Chromium/Chromebook testing.
"""

from __future__ import annotations

import argparse
import base64
import hashlib
import json
import os
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
import urllib.parse
import urllib.request
from pathlib import Path


class WebSocketError(RuntimeError):
    pass


class MinimalWebSocket:
    """Small RFC 6455 client sufficient for local Chrome DevTools."""

    def __init__(self, url: str, timeout: float = 60.0) -> None:
        parsed = urllib.parse.urlparse(url)
        if parsed.scheme != "ws" or not parsed.hostname:
            raise WebSocketError(f"Unsupported WebSocket URL: {url}")
        host = parsed.hostname
        port = parsed.port or 80
        path = parsed.path or "/"
        if parsed.query:
            path = f"{path}?{parsed.query}"
        self.sock = socket.create_connection((host, port), timeout=timeout)
        self.sock.settimeout(timeout)
        key = base64.b64encode(os.urandom(16)).decode("ascii")
        request = (
            f"GET {path} HTTP/1.1\r\n"
            f"Host: {host}:{port}\r\n"
            "Upgrade: websocket\r\n"
            "Connection: Upgrade\r\n"
            f"Sec-WebSocket-Key: {key}\r\n"
            "Sec-WebSocket-Version: 13\r\n"
            "\r\n"
        )
        self.sock.sendall(request.encode("ascii"))
        response = bytearray()
        while b"\r\n\r\n" not in response:
            chunk = self.sock.recv(4096)
            if not chunk:
                raise WebSocketError("Connection closed during WebSocket handshake.")
            response.extend(chunk)
        header, _, remainder = bytes(response).partition(b"\r\n\r\n")
        status_line = header.split(b"\r\n", 1)[0]
        if b" 101 " not in status_line:
            raise WebSocketError(
                f"WebSocket handshake failed: {status_line.decode('latin-1')}"
            )
        self._buffer = bytearray(remainder)

    def _read_exact(self, length: int) -> bytes:
        while len(self._buffer) < length:
            chunk = self.sock.recv(max(4096, length - len(self._buffer)))
            if not chunk:
                raise WebSocketError("WebSocket connection closed unexpectedly.")
            self._buffer.extend(chunk)
        data = bytes(self._buffer[:length])
        del self._buffer[:length]
        return data

    def _send_frame(self, opcode: int, payload: bytes) -> None:
        mask = os.urandom(4)
        length = len(payload)
        header = bytearray([0x80 | opcode])
        if length < 126:
            header.append(0x80 | length)
        elif length < 65536:
            header.append(0x80 | 126)
            header.extend(struct.pack("!H", length))
        else:
            header.append(0x80 | 127)
            header.extend(struct.pack("!Q", length))
        header.extend(mask)
        masked = bytes(byte ^ mask[index % 4] for index, byte in enumerate(payload))
        self.sock.sendall(bytes(header) + masked)

    def send_text(self, text: str) -> None:
        self._send_frame(0x1, text.encode("utf-8"))

    def receive_text(self) -> str:
        fragments = bytearray()
        while True:
            first, second = self._read_exact(2)
            final = bool(first & 0x80)
            opcode = first & 0x0F
            masked = bool(second & 0x80)
            length = second & 0x7F
            if length == 126:
                length = struct.unpack("!H", self._read_exact(2))[0]
            elif length == 127:
                length = struct.unpack("!Q", self._read_exact(8))[0]
            mask = self._read_exact(4) if masked else b""
            payload = self._read_exact(length)
            if masked:
                payload = bytes(
                    byte ^ mask[index % 4] for index, byte in enumerate(payload)
                )
            if opcode == 0x8:
                raise WebSocketError("Chrome closed the DevTools WebSocket.")
            if opcode == 0x9:
                self._send_frame(0xA, payload)
                continue
            if opcode == 0xA:
                continue
            if opcode in (0x0, 0x1, 0x2):
                fragments.extend(payload)
                if final:
                    return bytes(fragments).decode("utf-8")

    def close(self) -> None:
        try:
            self._send_frame(0x8, b"")
        except Exception:
            pass
        try:
            self.sock.close()
        except Exception:
            pass


class DevToolsClient:
    def __init__(self, websocket: MinimalWebSocket) -> None:
        self.websocket = websocket
        self.next_id = 1

    def send(self, method: str, params: dict | None = None) -> dict:
        command_id = self.next_id
        self.next_id += 1
        message = {"id": command_id, "method": method, "params": params or {}}
        self.websocket.send_text(json.dumps(message))
        while True:
            incoming = json.loads(self.websocket.receive_text())
            if incoming.get("id") != command_id:
                # Events are intentionally ignored; commands are synchronous.
                continue
            if "error" in incoming:
                raise RuntimeError(
                    f"DevTools command {method} failed: {incoming['error']}"
                )
            return incoming.get("result", {})

    def evaluate(self, expression: str):
        result = self.send(
            "Runtime.evaluate",
            {
                "expression": expression,
                "returnByValue": True,
                "awaitPromise": True,
            },
        )
        if "exceptionDetails" in result:
            raise RuntimeError(f"Page evaluation failed: {result['exceptionDetails']}")
        return result.get("result", {}).get("value")


KEY_DEFINITIONS = {
    "space": (" ", "Space", 32),
    "a": ("a", "KeyA", 65),
    "x": ("x", "KeyX", 88),
    "bracket_left": ("[", "BracketLeft", 219),
    "bracket_right": ("]", "BracketRight", 221),
    "enter": ("Enter", "Enter", 13),
    "backspace": ("Backspace", "Backspace", 8),
}


def dispatch_key(
    client: DevToolsClient, event_type: str, key_name: str
) -> None:
    key, code, virtual_key_code = KEY_DEFINITIONS[key_name]
    client.send(
        "Input.dispatchKeyEvent",
        {
            "type": event_type,
            "key": key,
            "code": code,
            "windowsVirtualKeyCode": virtual_key_code,
            "nativeVirtualKeyCode": virtual_key_code,
        },
    )


def tap_key(client: DevToolsClient, key_name: str) -> None:
    dispatch_key(client, "keyDown", key_name)
    dispatch_key(client, "keyUp", key_name)


def capture_png(client: DevToolsClient, output_dir: Path, name: str) -> bytes:
    result = client.send(
        "Page.captureScreenshot",
        {"format": "png", "fromSurface": True},
    )
    data = base64.b64decode(result["data"])
    (output_dir / f"{name}.png").write_bytes(data)
    return data


def describe(data: bytes) -> str:
    return f"{len(data)} bytes, sha256 {hashlib.sha256(data).hexdigest()[:12]}"


def free_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
        sock.bind(("127.0.0.1", 0))
        return int(sock.getsockname()[1])


def wait_for_page_target(port: int, timeout: float = 30.0) -> str:
    deadline = time.monotonic() + timeout
    last_error = None
    while time.monotonic() < deadline:
        try:
            with urllib.request.urlopen(
                f"http://127.0.0.1:{port}/json/list", timeout=5
            ) as response:
                targets = json.load(response)
            for target in targets:
                if target.get("type") == "page" and target.get(
                    "webSocketDebuggerUrl"
                ):
                    return str(target["webSocketDebuggerUrl"])
        except Exception as error:  # Chrome is still starting.
            last_error = error
        time.sleep(0.25)
    raise RuntimeError(f"Chrome DevTools target did not appear: {last_error}")


def page_status(client: DevToolsClient) -> dict:
    value = client.evaluate(
        """
        (() => {
            const screen = document.getElementById('screen');
            const spinner = document.getElementById('qtspinner');
            const shadow = document.getElementById('qt-shadow-container');
            return JSON.stringify({
                readyState: document.readyState,
                screenDisplay: screen ? getComputedStyle(screen).display : null,
                spinnerDisplay: spinner ? getComputedStyle(spinner).display : null,
                shadowHost: !!shadow,
                href: location.href
            });
        })()
        """
    )
    if not isinstance(value, str):
        raise RuntimeError(f"Unexpected page status value: {value!r}")
    return json.loads(value)


def wait_for_qt_loaded(
    client: DevToolsClient, chrome_process: subprocess.Popen, timeout: float = 120.0
) -> dict:
    deadline = time.monotonic() + timeout
    last_status = None
    last_error = None
    while time.monotonic() < deadline:
        if chrome_process.poll() is not None:
            raise RuntimeError(
                f"Chrome exited before Qt loaded (code {chrome_process.returncode})."
            )
        try:
            status = page_status(client)
            last_status = status
            if (
                status["readyState"] == "complete"
                and status["screenDisplay"] == "block"
                and status["spinnerDisplay"] == "none"
                and status["shadowHost"]
            ):
                return status
        except Exception as error:
            last_error = error
        time.sleep(0.5)
    raise RuntimeError(
        f"Qt WebAssembly view did not reach loaded state; "
        f"last status={last_status!r}, last error={last_error!r}"
    )


def wait_for_stable_screenshot(
    client: DevToolsClient,
    output_dir: Path,
    name: str,
    timeout: float = 20.0,
) -> bytes:
    deadline = time.monotonic() + timeout
    previous = None
    attempts = 0
    while time.monotonic() < deadline:
        attempts += 1
        current = capture_png(client, output_dir, name)
        if previous is not None and current == previous:
            return current
        previous = current
        time.sleep(0.5)
    raise RuntimeError(
        f"Initial application view did not become static within {timeout:.0f}s "
        f"after {attempts} screenshots."
    )


def run_interaction_checks(
    client: DevToolsClient, output_dir: Path, screenshot_log
) -> None:
    passed = 0

    def record(name: str, data: bytes) -> bytes:
        screenshot_log.append(f"{name}: {describe(data)}")
        print(f"SCREENSHOT {name}: {describe(data)}")
        return data

    def check(condition: bool, message: str) -> None:
        nonlocal passed
        if not condition:
            raise AssertionError(message)
        passed += 1
        print(f"PASS: {message}")

    client.send("Page.bringToFront")
    # Click inside the viewport to ensure the page has keyboard focus.
    for event_type in ("mousePressed", "mouseReleased"):
        client.send(
            "Input.dispatchMouseEvent",
            {
                "type": event_type,
                "x": 500,
                "y": 400,
                "button": "left",
                "clickCount": 1,
            },
        )
    time.sleep(0.2)

    stowed = record(
        "01_stowed",
        wait_for_stable_screenshot(client, output_dir, "01_stowed"),
    )

    # 1. Deploy with Space, then observe sustained orbital motion while coasting.
    tap_key(client, "space")
    time.sleep(0.8)
    deployed = record("02_deployed", capture_png(client, output_dir, "02_deployed"))
    check(deployed != stowed, "Space deploy changes the rendered flight view")

    time.sleep(0.8)
    coasting = record("03_coasting", capture_png(client, output_dir, "03_coasting"))
    check(coasting != deployed, "Deployed satellite continues moving over time")

    # 2. Hold A for sustained manual thrust, then release.
    dispatch_key(client, "keyDown", "a")
    time.sleep(1.1)
    manual_thrust = record(
        "04_manual_thrust_held",
        capture_png(client, output_dir, "04_manual_thrust_held"),
    )
    check(manual_thrust != coasting, "Held A changes the view under manual thrust")
    dispatch_key(client, "keyUp", "a")
    time.sleep(0.4)
    released = record(
        "05_manual_thrust_released",
        capture_png(client, output_dir, "05_manual_thrust_released"),
    )
    check(released != manual_thrust, "Releasing A returns to coasting motion")

    # 3. Pause with Space; the rendered view must become fully static.
    tap_key(client, "space")
    time.sleep(0.4)
    paused_a = record(
        "06_paused_a", capture_png(client, output_dir, "06_paused_a")
    )
    time.sleep(0.7)
    paused_b = record(
        "06_paused_b", capture_png(client, output_dir, "06_paused_b")
    )
    check(paused_a == paused_b, "Paused view remains static without advancing")

    # 4. Select the other prototype plan while paused.
    tap_key(client, "bracket_right")
    time.sleep(0.4)
    next_plan = record(
        "07_next_plan", capture_png(client, output_dir, "07_next_plan")
    )
    check(next_plan != paused_b, "Bracket-right changes the selected plan view")

    # 5. Commit while paused, then resume and observe transfer progress.
    tap_key(client, "enter")
    time.sleep(0.4)
    committed = record(
        "08_committed", capture_png(client, output_dir, "08_committed")
    )
    check(committed != next_plan, "Enter commits the selected transfer while paused")

    tap_key(client, "space")
    time.sleep(1.0)
    progress_a = record(
        "09_transfer_progress_a",
        capture_png(client, output_dir, "09_transfer_progress_a"),
    )
    check(progress_a != committed, "Resuming advances the active transfer view")
    time.sleep(0.7)
    progress_b = record(
        "09_transfer_progress_b",
        capture_png(client, output_dir, "09_transfer_progress_b"),
    )
    check(progress_b != progress_a, "Transfer progress continues over time")

    # 6. Abort while running; ordinary coasting continues.
    tap_key(client, "backspace")
    time.sleep(0.4)
    aborted_a = record(
        "10_aborted_a", capture_png(client, output_dir, "10_aborted_a")
    )
    check(aborted_a != progress_b, "Backspace aborts the active transfer")
    time.sleep(0.6)
    aborted_b = record(
        "10_aborted_b", capture_png(client, output_dir, "10_aborted_b")
    )
    check(aborted_b != aborted_a, "Orbital coasting continues after abort")

    # 7. Pause again and verify stability, then stow with X.
    tap_key(client, "space")
    time.sleep(0.4)
    paused_after_abort_a = record(
        "11_paused_after_abort_a",
        capture_png(client, output_dir, "11_paused_after_abort_a"),
    )
    time.sleep(0.7)
    paused_after_abort_b = record(
        "11_paused_after_abort_b",
        capture_png(client, output_dir, "11_paused_after_abort_b"),
    )
    check(
        paused_after_abort_a == paused_after_abort_b,
        "Pausing after abort freezes the flight again",
    )

    tap_key(client, "x")
    time.sleep(0.4)
    stowed_again = record(
        "12_stowed_again", capture_png(client, output_dir, "12_stowed_again")
    )
    check(stowed_again != paused_after_abort_b, "X stows and changes the view")

    print(f"All {passed} browser keyboard interaction checks passed.")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--chrome",
        default=os.environ.get("CHROME_PATH", "google-chrome"),
        help="Path to Chrome or Chromium.",
    )
    parser.add_argument("--url", required=True, help="Served Qt WebAssembly URL.")
    parser.add_argument(
        "--output-dir",
        default="/tmp/orbit-browser-interaction",
        help="Directory for screenshots and logs.",
    )
    args = parser.parse_args()

    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    profile_dir = Path(tempfile.mkdtemp(prefix="orbit-chrome-profile-"))
    chrome_log_path = output_dir / "chrome.log"
    screenshot_log: list[str] = []
    port = free_port()
    chrome_log = chrome_log_path.open("wb")
    chrome_process = None
    websocket = None
    exit_code = 1

    try:
        # Wait briefly for the static server to accept connections.
        server_deadline = time.monotonic() + 20.0
        while True:
            try:
                with urllib.request.urlopen(args.url, timeout=3) as response:
                    response.read(64)
                break
            except Exception as error:
                if time.monotonic() >= server_deadline:
                    raise RuntimeError(
                        f"WebAssembly server did not become ready: {error}"
                    )
                time.sleep(0.5)

        chrome_command = [
            args.chrome,
            "--headless=new",
            "--no-sandbox",
            "--disable-dev-shm-usage",
            "--disable-background-networking",
            "--disable-default-apps",
            "--disable-extensions",
            "--mute-audio",
            "--no-first-run",
            "--enable-webgl",
            "--use-gl=angle",
            "--use-angle=swiftshader",
            "--enable-unsafe-swiftshader",
            "--window-size=1280,800",
            f"--remote-debugging-port={port}",
            f"--user-data-dir={profile_dir}",
            "about:blank",
        ]
        chrome_process = subprocess.Popen(
            chrome_command,
            stdout=chrome_log,
            stderr=subprocess.STDOUT,
        )

        websocket_url = wait_for_page_target(port)
        websocket = MinimalWebSocket(websocket_url)
        client = DevToolsClient(websocket)
        client.send("Page.enable")
        client.send("Runtime.enable")
        client.send(
            "Emulation.setDeviceMetricsOverride",
            {
                "width": 1280,
                "height": 800,
                "deviceScaleFactor": 1,
                "mobile": False,
            },
        )
        client.send("Page.navigate", {"url": args.url})
        status = wait_for_qt_loaded(client, chrome_process)
        print(f"Qt WebAssembly loaded in Chrome: {status}")
        # Allow the initial frames to paint before establishing a static baseline.
        time.sleep(2.0)
        run_interaction_checks(client, output_dir, screenshot_log)
        exit_code = 0
    except Exception as error:
        print(f"FAIL: {error}", file=sys.stderr)
        try:
            if websocket is not None:
                client = DevToolsClient(websocket)
                print(f"Last page status: {page_status(client)}", file=sys.stderr)
        except Exception:
            pass
    finally:
        if websocket is not None:
            websocket.close()
        if chrome_process is not None:
            chrome_process.terminate()
            try:
                chrome_process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                chrome_process.kill()
                chrome_process.wait(timeout=5)
        chrome_log.close()
        (output_dir / "screenshots.log").write_text(
            "\n".join(screenshot_log) + ("\n" if screenshot_log else ""),
            encoding="utf-8",
        )
        shutil.rmtree(profile_dir, ignore_errors=True)
    return exit_code


if __name__ == "__main__":
    raise SystemExit(main())

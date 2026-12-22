# -*- coding: utf-8 -*-
"""Paced demo runner for the console chess program.

Feeds one command at a time into build/chess.exe (local two-player mode) so the
board is shown after every move. Works on Windows without extra packages.
"""
import os
import subprocess
import sys
import threading
import time

TESTS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TESTS_DIR)
EXE = os.path.join(ROOT, "build", "chess.exe")
DEMO_DIR = os.path.join(TESTS_DIR, "demos")

NAMES = ["castling", "promotion", "check", "checkmate"]
TITLES = {
    "castling": "Castling: blocked first, then white O-O and black O-O",
    "promotion": "Promotion: en passant, missing promotion piece rejected, g7h8q",
    "check": "Check: ignoring check is rejected, then block and capture the checker",
    "checkmate": "Checkmate: Fool's Mate, then the finished game rejects further moves",
}
MENU = [
    ("1", "castling"),
    ("2", "promotion (with en passant)"),
    ("3", "check and answer"),
    ("4", "checkmate"),
    ("all", "run all four"),
]


class OutputReader(threading.Thread):
    def __init__(self, pipe):
        threading.Thread.__init__(self)
        self.daemon = True
        self.pipe = pipe
        self.buf = bytearray()
        self.closed = False
        self.cond = threading.Condition()

    def run(self):
        while True:
            chunk = self.pipe.read(4096)
            if not chunk:
                with self.cond:
                    self.closed = True
                    self.cond.notify_all()
                break
            try:
                sys.stdout.buffer.write(chunk)
                sys.stdout.buffer.flush()
            except Exception:
                pass
            with self.cond:
                self.buf.extend(chunk)
                self.cond.notify_all()

    def clear(self):
        with self.cond:
            self.buf = bytearray()

    def wait_for(self, marker, timeout=15.0):
        data = marker.encode("utf-8")
        deadline = time.time() + timeout
        with self.cond:
            while True:
                if bytes(self.buf).endswith(data):
                    return True
                if self.closed:
                    return False
                remaining = deadline - time.time()
                if remaining <= 0:
                    return None
                self.cond.wait(min(remaining, 0.2))


def run_scenario(name, delay_ms):
    path = os.path.join(DEMO_DIR, name + ".txt")
    if not os.path.exists(path):
        print("Missing demo input: " + path)
        return 1
    with open(path, "r", encoding="utf-8-sig") as f:
        lines = [line.strip() for line in f if line.strip()]
    if len(lines) < 2:
        print("Demo input is empty: " + path)
        return 1

    print("")
    print("=" * 68)
    print("DEMO: " + TITLES.get(name, name))
    print("Input: tests\\demos\\" + name + ".txt   Delay: %d ms per command" % delay_ms)
    print("=" * 68)
    sys.stdout.flush()

    proc = subprocess.Popen(
        [EXE],
        cwd=ROOT,
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        bufsize=0,
    )
    reader = OutputReader(proc.stdout)
    reader.start()

    def send(line):
        proc.stdin.write((line + "\n").encode("utf-8"))
        proc.stdin.flush()

    try:
        # Wait for the mode prompt, then choose local two-player mode.
        if not reader.wait_for("请输入序号: "):
            print("\n[timeout waiting for mode prompt]")
            return 1
        reader.clear()
        if delay_ms > 0:
            time.sleep(min(delay_ms, 500) / 1000.0)
        sys.stdout.buffer.write(lines[0].encode("utf-8") + b"\n")
        sys.stdout.buffer.flush()
        send(lines[0])
        if not reader.wait_for("> "):
            print("\n[timeout waiting for command prompt after mode selection]")
            return 1

        for cmd in lines[1:]:
            reader.clear()
            sys.stdout.buffer.write(cmd.encode("utf-8") + b"\n")
            sys.stdout.buffer.flush()
            if delay_ms > 0:
                time.sleep(delay_ms / 1000.0)
            send(cmd)
            if cmd in ("quit", "exit"):
                break
            ok = reader.wait_for("> ")
            if ok is None:
                print("\n[timeout waiting for prompt after: " + cmd + "]")
                return 1
            if ok is False:
                break
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
        reader.join(timeout=2)
        return 0 if proc.returncode in (0, None) else proc.returncode
    finally:
        try:
            proc.stdin.close()
        except Exception:
            pass
        if proc.poll() is None:
            proc.kill()


def main():
    args = sys.argv[1:]
    scenario = args[0].strip().lower() if args else ""
    delay_ms = 900
    if len(args) > 1:
        try:
            delay_ms = max(0, int(args[1]))
        except ValueError:
            print("Delay must be an integer in milliseconds.")
            return 2

    if not os.path.exists(EXE):
        print("build\\chess.exe not found. Run build.cmd build first.")
        return 1

    if not scenario:
        print("Console demo scripts (local two-player mode):")
        for key, text in MENU:
            print("  %-4s %s" % (key, text))
        try:
            scenario = input("Select 1-4 or all (default 1): ").strip().lower()
        except EOFError:
            scenario = ""
        if not scenario:
            scenario = "1"

    aliases = {
        "1": ["castling"], "2": ["promotion"], "3": ["check"], "4": ["checkmate"],
        "castling": ["castling"], "promotion": ["promotion"],
        "check": ["check"], "checkmate": ["checkmate"], "foolsmate": ["checkmate"],
        "all": NAMES,
    }
    if scenario not in aliases:
        print("Unknown scenario: " + scenario)
        print("Usage: demo.cmd [castling|promotion|check|checkmate|all] [delayMs]")
        return 2

    for name in aliases[scenario]:
        rc = run_scenario(name, delay_ms)
        if rc:
            print("Demo failed: %s (exit %s)" % (name, rc))
            return rc
    print("")
    print("Demo finished.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
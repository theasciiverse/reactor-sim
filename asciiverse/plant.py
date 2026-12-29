"""Reactor Simulator in a pseudo-terminal on any system, and an operator that
runs the plant from the session log, for play-check.py and record-preview.py.
Needs pyte and ptyprocess (on Windows pywinpty).
"""
import math
import os
import re
import subprocess
import sys
import threading
import time

import pyte

WINDOWS = sys.platform == "win32"
PROMPT = "h = help]:"
CODES = re.compile(r"\x1b\[[0-9;?]*[A-Za-z]")
EFFICIENCY = {"Easy": .95, "Normal": .90, "Hard": .85, "Nightmare": .75}
SCRAM = {"Easy": 1000, "Normal": 900, "Hard": 850, "Nightmare": 800}


class Game:
    """home is a throwaway folder: the game keeps its files in home/state."""

    def __init__(self, program, home, cols=100, rows=30, log="debug", data=None):
        self.home = home
        self.log = os.path.join(home, "reactor.log")
        open(self.log, "w").close()
        self.size = cols, rows
        self.screen = pyte.Screen(cols, rows)
        self.stream = pyte.Stream(self.screen)
        self.output = []  # (seconds since the start, text)
        self.started = time.time()
        self.changed = 0.0
        env = {k: v for k, v in os.environ.items()
               if not k.startswith(("VTE_", "TERM_PROGRAM", "KITTY_", "WT_", "TMUX", "XDG_"))}
        env.update(HOME=home, USERPROFILE=home, XDG_STATE_HOME=os.path.join(home, "state"),
                   XDG_DATA_HOME=data or os.path.join(home, "data"),
                   LOG_LEVEL=log, TERM="xterm-256color", COLORTERM="truecolor",
                   LANG="C.UTF-8", USER="player", LOGNAME="player")
        if WINDOWS:
            from winpty import PtyProcess
            script = os.path.join(home, "reactor.cmd")
            with open(script, "w") as file:
                file.write(f"@{subprocess.list2cmdline([program])} 2>\"{self.log}\"\n@exit %errorlevel%\n")
            self.pty = PtyProcess.spawn(["cmd.exe", "/c", script], dimensions=(rows, cols), env=env)
        else:
            from ptyprocess import PtyProcessUnicode
            self.pty = PtyProcessUnicode.spawn(
                ["/bin/sh", "-c", 'log=$1; shift; exec "$@" 2>"$log"', "sh", self.log, program],
                dimensions=(rows, cols), env=env)
        threading.Thread(target=self.read, daemon=True).start()

    def read(self):
        while True:
            try:
                text = self.pty.read(65536)
            except Exception:
                return
            for query, answer in (("\x1b[6n", "\x1b[1;1R"), ("\x1b[c", "\x1b[?62;22c")):
                if query in text:
                    self.pty.write(answer)
            at = time.time() - self.started
            # pyte loses the rest of a line after an emoji selector
            self.stream.feed(re.sub(r"\ufe0f|\x1b\[[<>?][0-9;]*[a-z]", "", text))
            self.changed = time.time()
            self.output.append((at, text))  # last: whoever waits for it looks at the screen next

    def lines(self):
        return [line.rstrip() for line in self.screen.display]

    def shows(self, text):
        return any(text in line for line in self.lines())

    def text(self):
        """Everything printed so far, without color codes."""
        return CODES.sub("", "".join(t for _, t in list(self.output)))

    def entries(self, what):
        with open(self.log, encoding="utf-8", errors="replace") as file:
            return re.findall(rf"^[\d.]+ {what}\b(.*)$", file.read(), re.M)

    def state(self):
        """The newest state in the log, as a dictionary."""
        with open(self.log, encoding="utf-8", errors="replace") as file:
            line = [l for l in file if re.match(r"[\d.]+ (start|turn|end) ", l)][-1]
        found = {}
        for key, value in re.findall(r"(\w+)=(\"[^\"]*\"|\S+)", line):
            number = re.match(r"-?[\d.]+", value)
            found[key] = float(number[0]) if number else value.strip('"')
        return found

    def fail(self, what):
        print("\n".join(self.lines()))
        self.stop()
        sys.exit(f"MISSING: {what}")

    def wait(self, what, ready, seconds=20, tell=True):
        end = time.time() + seconds
        while not ready():
            if time.time() > end or not self.pty.isalive():
                self.fail(what)
            time.sleep(0.004)
        if tell:
            print(f"{time.time() - self.started:5.1f} s  {what}", flush=True)

    def type(self, text):
        self.pty.write(text + "\r")

    def send(self, text, answers=PROMPT):
        """Types a line and waits for the next prompt (or one of `answers`);
        returns what was printed."""
        answers = (answers, ) if isinstance(answers, str) else (PROMPT, *answers)
        before = len(self.output)
        self.type(text)
        said = ""

        def ready():
            nonlocal said
            said = CODES.sub("", "".join(t for _, t in self.output[before:]))
            return said.rstrip().endswith(answers) and time.time() - self.changed > (0.05 if WINDOWS else 0.008)
        self.wait(f"{answers!r} after {text!r}", ready, tell=False)
        return said

    def leaves(self, text):
        self.type(text)
        end = time.time() + 10
        while self.pty.isalive():
            if time.time() > end:
                self.fail("the end")
            time.sleep(0.05)
        assert not self.pty.exitstatus, f"exit code {self.pty.exitstatus}"
        print("         left")

    def stop(self):
        try:
            self.pty.terminate(force=True)
        except Exception:
            pass


def output_at(temp, level):
    """Megawatts in balance at this core temperature (src/turbine.cpp)."""
    share = max(.10, min(.36, .36 * (1 - ((temp - 550) / 500) ** 2)))
    return 5.6 * (temp - 30) * share * EFFICIENCY[level]


def rods_for(state, wanted):
    """The rod setting that holds a core temperature (src/physics.cpp)."""
    worth = 4 - .016 * state["xenon"] - 2 * (1 - state["fuel"] / 100) - .002 * (wanted - 30)
    low, high = 0.0, 1.0
    for _ in range(30):
        x = (low + high) / 2
        low, high = (x, high) if 4.8 * (x - math.sin(2 * math.pi * x) / (2 * math.pi)) < worth else (low, x)
    return low


def order(state):
    """What a careful operator types next."""
    level = state["level"]
    if not state["running"]:
        if state["temp"] < .85 * SCRAM[level]:
            return "reset"
        return "e" if state["eccs"] and state["temp"] > SCRAM[level] else ""
    if state["coolant"] < 45:
        return "r"
    if state["diesel"] < 30:
        return "df"
    if state["temp"] > .93 * SCRAM[level] and state["eccs"]:
        return "e"
    if not state["turbine"] and state["temp"] > 230:
        return "t"
    wanted = min((t for t in range(210, 560, 5)), key=lambda t: abs(output_at(t, level) - state["demand"]))
    rods = rods_for(state, wanted) + (state["temp"] - wanted) * .0004
    rods = max(state["rods"] - .03, min(1, rods))
    return str(round(100 * rods, 1))

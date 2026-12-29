#!/usr/bin/env python3
"""Records the catalog preview, asciiverse/reactor-sim.cast (hub/RECORDING.md):
a shift at 100x30, run by asciiverse/plant.py. Power goes up, trouble comes, an
achievement is won; then the rods are pulled too far and the plant trips.

    python3 asciiverse/record-preview.py out/reactor [out.cast]

Runs shifts until one is right. Needs pyte and ptyprocess.
"""
import json
import os
import sys
import tempfile
import time

from plant import Game, order

LONGEST = 56
TROUBLE = ("POWER SURGE", "PUMP FAILURE", "COOLANT LEAK", "XENON SPIKE", "LIGHTNING STRIKE", "STEAM LEAK")
program = os.path.abspath(sys.argv[1])
here = os.path.dirname(os.path.abspath(__file__))
target = sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, "reactor-sim.cast")


def shift(number):
    """One take; None unless it has some trouble, an achievement and a SCRAM."""
    game = Game(program, tempfile.mkdtemp())
    still = None

    def say(text, pause):
        for letter in text:
            game.pty.write(letter)
            time.sleep(0.13)
        time.sleep(0.15)
        game.send("")
        time.sleep(pause)

    try:
        game.wait("the levels", lambda: game.shows("q = quit):"), tell=False)
        time.sleep(1.5)
        say("3", 2.6)
        while (state := game.state())["turn"] < 13:
            text = order(state)
            if text.replace(".", "").isdigit():
                text = str(round(float(text)))
                if text == str(round(100 * state["target"])):
                    text = ""
            say(text, 1.3 if state["turn"] > 3 else 1.8)
        trouble = [what for what in TROUBLE if what in game.text()]
        if len(trouble) < 2 or "ACHIEVEMENT UNLOCKED" not in game.text() or state["scrams"]:
            return None
        while not game.state()["scrams"]:
            if time.time() - game.started > LONGEST - 6:
                return None
            say("0" if game.state()["target"] else "", 1.2)
        still = time.time() - game.started - 0.4
        time.sleep(2.2)
        say("e", 4.0)
        end = time.time() - game.started
        print(f"take {number}: {end:.0f} s, {trouble}, still at {still:.1f}", flush=True)
        return (end, still, list(game.output)) if end <= LONGEST else None
    finally:
        game.stop()


for number in range(1, 40):
    if found := shift(number):
        break
else:
    sys.exit("none of the takes was right")

end, still, output = found
header = {"version": 3, "term": {"cols": 100, "rows": 30, "type": "xterm-256color"},
          "timestamp": int(time.time()), "idle_time_limit": 2.0,
          "command": "reactor", "title": "Reactor Simulator",
          "env": {"TERM": "xterm-256color", "COLORTERM": "truecolor", "LANG": "C.UTF-8"}}
with open(target, "w", encoding="utf-8") as file:
    file.write(json.dumps(header) + "\n")
    before = 0.0
    for at, text in output:
        if at <= end:
            # the preview is silent
            file.write(json.dumps([round(at - before, 3), "o", text.replace("\a", "")], ensure_ascii=False) + "\n")
            before = at
    file.write(json.dumps([round(end - before, 3), "o", "\x1b[0m"]) + "\n")
print(f"{target}: {end:.0f} s, {os.path.getsize(target) / 1e3:.0f} kB")

"""Plays Reactor Simulator on any system: wrong commands, every page, a shift
with a careful operator, saving, loading, results, an old save taken over, a
lost plant, and a small window. Fails when something is not what it should be.
For the smoke workflow.

    python play-check.py PATH/TO/reactor
    (pip install pyte ptyprocess; on Windows pyte pywinpty)
"""
import os
import shutil
import sys
import tempfile

from plant import WINDOWS, Game, order

sys.stdout.reconfigure(line_buffering=True, encoding="utf-8")
program = os.path.abspath(sys.argv[1])
MORE, GO, LEAVE = "for more...", "to continue...", "to leave..."
ASK = "Enter = go on]:"


def begin(home, level, cols=100, rows=30, **more):
    game = Game(program, home, cols, rows, **more)
    game.wait("the levels", lambda: game.shows("q = quit):"))
    game.send(level)
    return game


def run(game, turns, seen=None):
    """A careful operator for so many turns; seen is called after each order."""
    end = game.state()["turn"] + turns
    waited = 0
    while (state := game.state())["turn"] < end and not state["over"]:
        said = game.send("" if waited > 3 else order(state), (MORE, ))
        while MORE in said:
            said = game.send("", (MORE, ))
        waited = waited + 1 if game.state()["turn"] == state["turn"] else 0
        if seen:
            seen()


def straight(game):
    """The boxes on the screen have a straight right edge."""
    lines = game.lines()
    for i, line in enumerate(lines[1:], 1):
        above = lines[i - 1]
        if line[:1] in "║╚╰│" and above[:1] in "╔╠║╭│" and line and above:
            wide = max(i for i, c in enumerate(line) if c != " ")
            assert line[wide] in "║╝╯│", line


print("--- a shift at 100x30")
home = tempfile.mkdtemp()
game = Game(program, home)
game.wait("the levels", lambda: game.shows("q = quit):"))
game.send("7", "q = quit):")
assert game.shows("Please type 1, 2, 3 or 4.")
game.send("2")
for wrong in ("start", "50x", "\\", "nan"):
    game.send(wrong)
    assert game.shows(f"Unknown command '{wrong}'"), game.lines()
assert game.state()["turn"] == 0, "a wrong command took a turn"
game.send("h", MORE)
assert game.shows("OPERATOR'S MANUAL")
game.send("", GO)
assert game.shows("MELTDOWN at: 1400")
straight(game)
game.send("")
run(game, 30, lambda: straight(game))
state = game.state()
print(f"         {state}")
assert state["score"] > 300 and state["scrams"] == 0, "the plant doesn't run"
for page, text in (("a", "First Steps"), ("stats", "OPERATOR EFFICIENCY"), ("log", "Total Entries")):
    game.send(page, GO)
    assert game.shows(text), game.lines()
    straight(game)
    game.send("")
game.send("p")
game.send("40")
assert game.shows("Use 'p' to resume") and game.shows("PAUSED")
game.send("p")

print("--- saving and loading")
folder = os.path.join(home, "state", "reactor-sim")
for _ in range(2):  # the second time over the first
    game.send("save")
    assert game.shows("Game saved successfully!"), game.lines()
    saved = game.state()
    run(game, 3)
assert game.state()["turn"] == saved["turn"] + 3
game.send("load")
assert game.shows("Game loaded successfully!"), game.lines()
assert game.shows(f"TURN:{saved['turn']:4.0f}"), game.lines()
game.send("")
assert game.state()["turn"] == saved["turn"] + 1
game.send("q", ASK)
assert game.shows("This game is not saved."), game.lines()
game.send("what", ASK)
game.send("")  # go on
game.send("save")
saved = game.state()
game.send("q", LEAVE)  # nothing to lose, so no question
assert game.shows("FINAL RESULTS") and game.shows("NEW HIGH SCORE!")
best = game.state()["score"]
game.leaves("")
print(f"         {sorted(os.listdir(folder))}")
assert sorted(os.listdir(folder)) == ["achievements", "highscore_Normal", "save"]
assert not os.path.exists(os.path.join(home, "data")), "files outside the state folder"

game = begin(home, "2")
assert game.shows(f"HIGH:{best:7.0f}") and game.shows(f"{saved['achievements']:.0f}/16"), game.lines()
game.send("l")
assert game.shows(f"TURN:{saved['turn']:4.0f}"), game.lines()
game.stop()

print("--- files from the original's folder")
data = tempfile.mkdtemp()
shutil.copytree(folder, os.path.join(data, "reactor-sim"))
other = tempfile.mkdtemp()
game = begin(other, "2", data=data)
assert game.shows(f"HIGH:{best:7.0f}"), game.lines()
game.stop()
assert len(os.listdir(os.path.join(data, "reactor-sim"))) == 3, "the originals are gone"

print("--- a lost plant at 80x28")
game = begin(tempfile.mkdtemp(), "4", 80, 28)
game.send("da")
game.send("t")
assert not game.state()["turbine"]
for turn in range(400):
    state = game.state()
    said = game.send("0" if state["running"] else "reset" if state["temp"] < 700 and turn % 2 else "",
                     (MORE, LEAVE))
    while MORE in said:
        said = game.send("", (MORE, LEAVE))
    if LEAVE in said:
        break
    top = next((i for i, line in enumerate(game.lines()) if "REACTOR DASHBOARD" in line), None)
    assert top is not None and top > 0, game.lines()
assert game.state()["over"], "the plant can't be lost"
print(f"         {game.state()}")
assert "GAME OVER: " + game.state()["over"] in game.text()
assert game.shows("Turns Survived"), game.lines()
game.leaves("")
print("ok")

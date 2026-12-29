# Reactor Simulator

One nuclear power plant, one operator, and a city that wants its electricity:
300 megawatts at night, 800 when everybody cooks. You have the control rods, the
coolant, a turbine and a diesel. The plant has pumps that fail, storms, and
xenon, which remembers what you did three hours ago.

This is the Asciiverse edition: `PATCHES.md` lists what it changes. The game is
amyanger's, from https://github.com/amyanger/reactor-sim

## Play

    av install reactor-sim
    av play reactor-sim

It runs on Linux, macOS and Windows, in a window of **80x28 or larger**; from
80x30 on every turn fits in one piece. It is one small program, `reactor`: a release
archive from this repository works on its own too. Nothing is sent anywhere.

## How it works

Pick a level, then type a line and press Enter. A number sets the control rods:
100 is fully in, 0 fully out, and they move 5% a turn at most. Enter alone lets a
turn pass, six minutes in the plant. Points come from power delivered to the grid,
with a bonus while you give the city 95 to 110% of what it asks for.

| Command | Action |
| --- | --- |
| `0` to `100` | Set the control rods, and one turn passes |
| Enter | One turn |
| `t` | Turbine on or off |
| `r` | More coolant, +40% (a turn and 50 points) |
| `e` | Emergency cooling (100 points, then 10 turns to recharge) |
| `d`, `df`, `da` | Diesel on or off, refill it (a turn and 25 points), automatic start |
| `reset` | Restart after an emergency shutdown, once the core has cooled |
| `s`, `l` | Save, load |
| `p` | Pause |
| `a`, `stats`, `log` | Achievements, statistics, operator log |
| `tips`, `sound` | Tips, terminal bell: on or off |
| `h`, `q` | Help, quit |

| Level | Shutdown at | Meltdown at | Events | Points |
| --- | --- | --- | --- | --- |
| Easy | 1000 °C | 1600 °C | 1 turn in 15 | x1 |
| Normal | 900 °C | 1400 °C | 1 in 10 | x2 |
| Hard | 850 °C | 1250 °C | 1 in 7 | x3 |
| Nightmare | 800 °C | 1100 °C | 1 in 5 | x5 |

The game is over when the core melts or the containment gives way. There is no
last turn: play for the high score, one per level, and the 16 achievements.

## Files

The saved game, high scores and achievements are in
`$XDG_STATE_HOME/reactor-sim`, else `~/.local/state/reactor-sim`, on Windows
`%LOCALAPPDATA%\reactor-sim`. Files of the original edition are copied from its
own folder the first time. If something goes wrong,
`LOG_LEVEL=debug reactor 2>reactor.log` keeps a log of the session.

## Build from source

With a C++17 compiler and make:

    git clone https://github.com/theasciiverse/reactor-sim.git
    cd reactor-sim
    make && ./reactor

`make test` runs the unit tests, `make asan` runs them with sanitizers. The
physics is simplified and tuned for play; its numbers are in `src/constants.h`.

This is a game. Don't use it as a reference for operating a real reactor.

## License

MIT, see [LICENSE](LICENSE).

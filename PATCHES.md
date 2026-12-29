# Changes from upstream

This is the Asciiverse packaging of
[C++ Nuclear Reactor Simulator](https://github.com/amyanger/reactor-sim) by
amyanger, a turn-based power plant for the terminal in C++17 (MIT, `LICENSE`).
Upstream is the `upstream` remote; this build is `main` at be50cac (October 19,
2026), which calls itself v1.0 on screen. The `asciiverse` branch carries the
changes below. The physics, the events, the scoring and all numbers are
upstream's.

## Code

- **State folder** (`src/persistence.cpp`): the saved game, high scores and
  achievements are kept in `$XDG_STATE_HOME/reactor-sim`, else
  `~/.local/state/reactor-sim` (Windows: `%LOCALAPPDATA%\reactor-sim`), not in the
  data folder. Files already in the data folder are copied once.
- **Windows** (`src/persistence.cpp`, `src/screen.cpp`, `tests/test_main.cpp`): a
  native build. Saving a second time replaces the file there too, folder names in
  any script work, and the console is set to UTF-8 and colors while the game runs.
- **Screen** (`src/screen.cpp`, `src/screen.h`, new; a line in `src/renderer.cpp`):
  everything printed goes through a filter. Boxes have a straight right edge (many
  lines ended short of it or past it), long lines break between words, the manual
  comes a page at a time where the window is too low for it, and a turn that is
  too tall loses its blank lines, then the lines between its sections; only then
  the news and the dashboard get a page each.
- **Sound** (`src/renderer.cpp`): `sound` now turns off every bell; the alarms and
  the coolant warning rang on.
- **Diesel** (`src/weather.cpp`): a diesel started by a storm stops by itself again
  like any other automatic start. It ran until its tank was empty.
- **Choosing a level** (`src/main.cpp`): anything but 1 to 4 or a level's name asks
  again; it used to start a Normal game, `q` included. `q` leaves, Enter is Normal.
- **Wrong commands** (`src/input.cpp`): arrow keys and other control codes in an
  unknown command are not sent back to the screen, where they moved the cursor.
- **Leaving** (`src/input.cpp`, `src/reactor_state.h`): `q` asks first when turns were
  played since the last save: quit, save and quit, or go on.
- **The end** (`src/reactor.cpp`): the results wait for Enter, because a launcher
  takes the screen back at once.
- **Session log** (`src/session.cpp`, `src/session.h`, new): `LOG_LEVEL=info reactor
  2>reactor.log` has the plant's events and the result, `debug` adds every line
  typed and the state after it.
- `src/renderer.cpp`: numbers in the score box are right-aligned.
- `tests/`: tests for all this; the tests use a throwaway state folder.

The game opens no connections and looks for no updates.

## Packaging

- Upstream's workflow is removed on this branch; `asciiverse/build.sh` runs its
  tests.
- `.github/workflows/asciiverse-release.yml`, `asciiverse/build.sh` (new): av
  archives for Linux (static), macOS and Windows, on x86-64 and ARM64, plus
  SHA256SUMS, on a `*-av.*` tag.
- `.github/workflows/asciiverse-smoke.yml`, `asciiverse/smoke-local.py`,
  `asciiverse/play-check.py`, `asciiverse/plant.py` (new): hub's smoke test against
  this repo's own release, then whole games by script.
- `asciiverse/record-preview.py` (new): the catalog preview.
- `asciiverse/reactor-sim.toml`, `.md`, `.cast` (new): the catalog manifest, store
  page and preview.
- `README.md` is about this edition; `CLAUDE.md`, `PATCHES.md` and `UPSTREAM.md`
  are new, and `.gitignore` no longer names `CLAUDE.md`.

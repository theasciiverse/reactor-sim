# Reactor Simulator (Asciiverse packaging)

amyanger's turn-based power plant (C++17, no libraries, MIT), packaged for the
Asciiverse catalog (id `reactor-sim`, binary `reactor`, kind `game`, genre
`simulation`). Not our code: keep our changes small and separate, and list every
one in PATCHES.md. The physics and the scoring stay as upstream made them.

- `upstream` is github.com/amyanger/reactor-sim (branch `main`, no tags); ours is
  branch `asciiverse`, `origin` github.com/theasciiverse/reactor-sim.
- Build: `make`; test: `make test`. `asciiverse/build.sh` lays out the archive in
  `out/`.
- All output passes `src/screen.cpp`, so new boxes from upstream get straight edges
  and new long lines wrap without further work.
- Play it by script: `python3 asciiverse/play-check.py reactor` (under a minute,
  its own scratch folders). `asciiverse/plant.py` runs the plant from the session
  log; its two formulas follow `src/turbine.cpp` and `src/physics.cpp`.
- Never run the game or its tests on real saves: set `HOME` and `XDG_STATE_HOME`.
- Release: tag `v<version>+<date of upstream's last commit>-av.<n>`, push it, then
  run `asciiverse-smoke.yml` with that tag.
- Preview: `python3 asciiverse/record-preview.py out/reactor`.
- Catalog drafts: `asciiverse/reactor-sim.toml` and `.md`, copied to hub. The author
  goes by the name amyanger only: use no other. Read new texts after a merge.

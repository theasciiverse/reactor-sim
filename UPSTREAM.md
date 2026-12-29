# For upstream

What could go back to [amyanger/reactor-sim](https://github.com/amyanger/reactor-sim).
Nothing has been sent; David decides.

1. `Renderer::drainMessages` ignores `soundEnabled`, so `sound` silences nothing
   but the bell on saving.
2. `WeatherSystem::update` starts the diesel without `dieselStartedByAuto`, so it
   never stops by itself.
3. Any input but 1 to 4 at the level menu starts a Normal game, `q` too.
4. Unknown commands are echoed with their control codes.
5. The right edges of most boxes don't line up: `std::left` stays on after
   `printBar`, and the paddings are counted by hand. The dashboard's bars have no
   edge at all.
6. Windows: `std::rename` doesn't replace a file, `HOME` is often missing, the
   console needs UTF-8 and ANSI codes switched on, `tests/test_main.cpp` needs
   `_putenv_s`.
7. Not changed here: `q` quits without asking, also when the game isn't saved.
8. Not changed here: a rod setting out of range is taken as the nearest end, so
   `-20` pulls the rods all the way out.
9. Not changed here: a score equal to the old one says NEW HIGH SCORE!.
10. Not changed here: a plant with 0% fuel still runs at 600 MW, because burnup
    only costs reactivity that the rods and the xenon still have to give.

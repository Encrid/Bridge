# src/bridge/bridge_cut.h

This header gives `BRIDGE_CUT(name)`, which a check of the source reads to know if its cut runs: `docs/intern/bridge/bridge_cut.c.md`.

It also gives `BRIDGE_ROUNDS(n, most, what)`, for a loop that repeats while something changes.
In a test build, it ends the program with a text when `n` rounds are more than `most`. So a cut that takes the end of a loop fails with a text, and the run does not hang.
In each other build, it does nothing.

In a test build, `BRIDGE_CUT(name)` compares the cut that runs with `BRIDGE_CUT_ID_<name>`. `docs/intern/bridge/bridge_cuts.def.md` gives each name.
In each other build, `BRIDGE_CUT(name)` is `false`, so the compiler drops the cut, and the build has no state of a cut.

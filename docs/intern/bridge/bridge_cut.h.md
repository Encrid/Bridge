# src/bridge/bridge_cut.h

This header gives `BRIDGE_CUT(name)`, which a check of the source reads to know if its cut runs: `docs/intern/bridge/bridge_cut.c.md`.

In a test build, `BRIDGE_CUT(name)` compares the cut that runs with `BRIDGE_CUT_ID_<name>`. `docs/intern/bridge/bridge_cuts.def.md` gives each name.
In each other build, `BRIDGE_CUT(name)` is `false`, so the compiler drops the cut, and the build has no state of a cut.

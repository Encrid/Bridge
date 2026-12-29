# src/bridge/bridge_cut.c

This file holds the cut that a test build of Bridge runs. A cut takes out 1 check of the source, so that the rule of that check must fail by its claim.

## One test build for each cut

A build of each cut costs 1 compile of Bridge for each cut, and the test time is the constraint. So 1 test build holds each cut, and a test program selects 1 cut by its name at run time.
The build of Bridge that ships has no cut and no state of a cut: `docs/intern/bridge/bridge_cut.h.md`.

## The conditions

1. Outside `BRIDGE_TEST_BUILD`, each `BRIDGE_CUT(name)` is the constant `false`, and this file holds no function.
2. `bridge_cut_select` refuses a name that is not a cut, and a row claims the refusal.
3. The program `rules` runs the build that ships. The program `rules-cut` links the archive `bridge-cut`, and a run with a cut runs it: `tests/support/cut`. A case that needs both names both, so `test.py` builds only the programs that the case needs.
4. The program prints `cut: <name>` once it selects a cut. The rule `scans` of `tests/shared/drawn.py` claims 3 things. Each cut is selected by a run, and each selected name is a cut. The sources and the list have the same names.
5. The table of `tests/rules/rules_cuts_table.c` gives each cut the run that must notice it. The rules `cuts-first` to `cuts-sixth` start that run with the cut, and it must find a fault. The rules `guarded`, `fenced`, `hedged`, `walled`, `moated` and `gated` run the parts with the cut `none`, and each must pass. A cut that ends the process is in a false row of its own.
   A run with a cut ends itself after a seed of 30 seconds. Its rule then fails with its name.

No package can hold a cut: `BRIDGE_CUT(name)` is `false` in it. The rule `shipped` of `tests/shared/drawn.py` refuses a shipped artifact that links the test build.

## Functions

| Function | Result |
| --- | --- |
| `cut_state` | Gives the place of the name of the cut that runs, which is empty for `none`. |
| `bridge_cut_is` | Tells whether the cut of a name runs. |
| `bridge_cut_select` | Selects the cut of a name, and gives 0. Gives -1 for a name that is not a cut, and keeps the cut that runs. |
| `bridge_cut_name` | Gives the name of the cut that runs. |

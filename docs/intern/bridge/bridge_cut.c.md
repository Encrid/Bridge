# src/bridge/bridge_cut.c

This file holds the cut that a test build of Bridge runs. A cut takes out 1 check of the source, so that the rule of that check must fail by its claim.

## One test build for each cut

A build of each cut costs 1 compile of Bridge for each cut, and the test time is the constraint. So 1 test build holds each cut, and a test program selects 1 cut by its name at run time.
The build of Bridge that ships has no cut and no state of a cut: `docs/intern/bridge/bridge_cut.h.md`.

## The conditions

1. Outside `BRIDGE_TEST_BUILD`, each `BRIDGE_CUT(name)` is the constant `false`, and this file holds no function.
2. `bridge_cut_select` refuses a name that is not a cut, and a row claims the refusal.
3. The programs `rules`, `seam` and `storage` run the build that ships. A run with a cut runs the same words in `rules-cut`, `seam-cut` or `storage-cut`, which links the archive `bridge-cut`: `tests/support/cut`. Each artifact names its program in the define `TEST_CUT_PROGRAM`, so `test.py` builds both programs for a case of one.
4. The program prints `cut: <name>` once it selects a cut. The case of `tests/shared/cut_names.py` claims 2 things. Each cut is selected by a false row, and each selected name is a cut.
5. The test build with the cut `none` runs a sample of the true rows. So it acts as the build that ships.

No package can hold a cut: `BRIDGE_CUT(name)` is `false` in it, and the cases of `tests/shared/cut_builds.py` refuse a shipped artifact that links the test build.

## Functions

| Function | Result |
| --- | --- |
| `cut_state` | Gives the place of the id of the cut that runs. |
| `bridge_cut_now` | Gives the id of the cut that runs, 0 for `none`. |
| `bridge_cut_select` | Selects the cut of a name, and gives 0. Gives -1 for a name that is not a cut, and keeps the cut that runs. |
| `bridge_cut_name` | Gives the name of the cut that runs. |
| `bridge_cut_count` | Ends the program with a text if `rounds` is more than `most`. `what` names the loop. |

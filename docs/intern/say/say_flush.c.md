# src/say/say_flush.c

This file tells the records that the gaps of a module still hold: `docs/intern/say/say_gap.c.md`.

## When

`say_flush_module` runs when the module stops at a barrier, in `settle_module` of `src/schedule/schedule_account.c`.
It runs again in `module_discard`, so an unload, a reload and `bridge_destroy` tell what is left.
A gap that holds nothing writes no record. A told gap is empty, so the second run writes only what came after the first.

## Functions

| Function | Result |
| --- | --- |
| `flush_systems` | Tells the held records of the systems and the observers that the module owns. |
| `flush_budget` | Tells the held records of each cause of `left`, with the sum of the changes not applied. |
| `say_flush_module` | Tells each held record of the module. These are of its systems, its budget, its barred destroys, its attaches to ids never handed, and its edits that changed nothing. |

# src/storage/storage_merge_shares.c

This file joins the shares of the modules by runs: `docs/intern/storage/storage_merge_space.c.md`.

## The join

The shares of both streams have the same layout, since it did not change since `since`. So each module and each range follow in the same order.
The join checks this: a head of a share or a range that differs from the base is a refusal.
For each range, the join copies the bytes in use of the base, except where a run of the delta replaces them.
It refuses a run of no byte, one that starts before the last one ends, and one that ends after the bytes in use.

## Functions

| Function | Result |
| --- | --- |
| `take_same` | Takes `n` bytes of both streams. Gives those of the delta, or null with a refusal when they differ. |
| `merge_run` | Puts the bytes of the base up to a run, then the run. Gives the end of the run. |
| `merge_range` | Joins one range. |
| `merge_share` | Joins the share of one module. |
| `storage_merge_shares_part` | Joins each share. |

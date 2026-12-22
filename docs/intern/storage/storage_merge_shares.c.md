# src/storage/storage_merge_shares.c

This file joins the shares of the modules by runs: `docs/intern/storage/storage_merge_space.c.md`.

## The join

The shares of both streams have the same layout, since it did not change since `since`. So each module and each range follow in the same order.
For each range, the join copies the bytes in use of the base, except where a run of the delta replaces them.
It refuses a run that is empty, out of its order, or past the bytes in use.

## Functions

| Function | Result |
| --- | --- |
| `merge_run` | Puts the bytes of the base up to a run, then the run. Gives the end of the run. |
| `merge_range` | Joins one range. |
| `merge_share` | Joins the share of one module. |
| `storage_merge_shares_part` | Joins each share. |

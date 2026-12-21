# src/storage/storage_merge_runs.c

This file joins the runs of the delta with a column of the base: `docs/intern/storage/storage_merge_part.c.md`.

## The join

`storage_merge_bytes` reads `runs` runs of the delta, and writes `rows` rows of `size` bytes.
Before each run, it puts the rows of the base up to the first row of the run. A row past the rows of the base, `was`, is 0.
Then it puts the values of the run. After the last run, it puts the rest of the rows the same way, and pads to 8 bytes.
For a toggle, it passes the bits of each run: `docs/intern/storage/storage_merge_bits.c.md` joins them.

A run must hold a row, begin no sooner than the run before it ends, and end no later than `rows`.
Else the join refuses: `a run of the delta is out of its order or past the rows of its table`.
A row past the base that no run holds is 0 in the join. So the join then fails the checksum of the delta.

## Functions

| Function | Result |
| --- | --- |
| `put_zeros` | Puts `n` zero bytes. |
| `put_base` | Puts the rows of `span` from the base, and 0 for each row past the base. |
| `is_run_fit` | Checks a run against the run before it and the rows of the table. |
| `copy_run` | Passes the bits of a run of a toggle, and copies its values. |
| `storage_merge_bytes` | Joins the values of one column, or the ids of the rows. |

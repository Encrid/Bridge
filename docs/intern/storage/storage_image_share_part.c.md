# src/storage/storage_image_share_part.c

This file writes the bytes of a range of a share in a delta: `docs/intern/storage/storage_image_space.c.md`.

## The form

In a delta, the shares start with `parted` and a zero. `parted` is 0 when the layout of the shares is new for `since`. The shares then follow whole.
Else each range holds a count of runs and a zero after its place and its length, and then each run.
A run states its first chunk and its count of chunks, then the bytes of those chunks in use. A share gives places in steps of 8 bytes, so they need no pad.

## Functions

| Function | Result |
| --- | --- |
| `is_chunk` | Whether a chunk of a range has a tick at or after `since`. |
| `next_run` | Finds the next run of such chunks. False when none is left. |
| `put_run` | Puts one run. |
| `storage_image_shares_parted` | Whether a delta holds the shares as runs. |
| `storage_image_share_part` | Puts the runs of one range in a delta. True when it put them. |

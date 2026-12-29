# src/storage/storage_image_ref_parts.c

This file writes the references of a delta in parts: `docs/intern/storage/storage_image_refs.c.md` tells the whole form.

## The parts

The parts start as the whole form does, with `ref_high`, `ref_free` and `ref_used`. The fourth number is 1, not 0.
Then come the count of runs and the count of pages.

A run is each row of entries with a stamp at or after `since`: its first entry, its count, then each entry of 32 bytes.
A page is each page of `STAMP_PAGE` entities with a stamp at or after `since`: its number, a zero, then its heads.
Its heads are `by_target` of the page, then `by_holder` of the page. The last page holds only the heads up to `high`.

When the parts cost as much as the whole form, the delta holds the section whole.
A world with no pool, or with no stamps, also puts the whole form.

## Functions

| Function | Result |
| --- | --- |
| `count_runs` | Counts the runs of stamped entries, and gives their bytes. |
| `count_pages` | Counts the stamped pages of the heads, and gives their bytes. |
| `put_runs` | Puts each run, with its entries. |
| `put_pages` | Puts each stamped page, with its heads. |
| `storage_delta_refs` | Puts the section 7 in parts. Gives false, with nothing put, when the parts are not smaller than the whole form or the world has no stamps. |

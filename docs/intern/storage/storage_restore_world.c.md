# src/storage/storage_restore_world.c

This file reads two sections of an image, 2 and 3: `docs/intern/storage/storage_image_world.c.md`.

## The checks

A flag must be 0 or 1, and the ticks must equal the ticks of the header.
The count of the id ranges must equal the count of the world.
Each `low` must be from the word of `first` up to the word after the last id of its range.
A lower `low` lets `storage_take_ranged` take the spare ids of another range.
The spare bits come in the next section. So `docs/intern/storage/storage_check_index.c.md` checks after the write that no free id is before `low`.

The index must hold its entry 0, and at most `entities` entries, and its free head must be below `high`.
It must hold each id of the ranges, or the common ids would take the rest of a range.
The entries themselves are checked after the write: `docs/intern/storage/storage_check_index.c.md`.

The pass that writes sets each entry of the index and each bit of `spare` and `husks` past `high` to zero.
The checks after the write look up the ids of a spawn block and of a clone there: `docs/intern/storage/storage_check_queue.c.md`.
With the entries of before, an apply would take or refuse the same image by what the world held.
A valid world has no bit of `spare` there. An image that is refused after the write can leave some, and the usage of the world counts them.

## Functions

| Function | Result |
| --- | --- |
| `set_world` | Writes the values of the section 2. |
| `read_ranges` | Reads the `low` of each id range. |
| `storage_restore_world` | Reads the section 2. |
| `clear_past` | Sets the index, `spare` and `husks` past `high` to zero. |
| `storage_restore_index` | Reads the section 3, and keeps `high` in the stream for the sections after it. |

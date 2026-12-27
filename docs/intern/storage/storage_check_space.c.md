# src/storage/storage_check_space.c

This file checks the places in the columns, for `docs/intern/storage/storage_check_world.c.md`.

## The places

The places are the gaps of the region, the block of each live table, and the cells and list record that each type owns.
Each place takes a whole count of 16 bytes, as `block_column_regrow` does.
In the order of their start, each place must start at or after the end of the place before it.

## Functions

| Function | Result |
| --- | --- |
| `by_at` | Orders two places by their start, and an empty one before one with bytes. |
| `storage_check_apart` | Sorts places, and gives how many bytes below `used` none of them holds. `SPACE_OVERLAPS` if two overlap, or if one ends past `used`. |
| `add_place` | Adds a place of `len` bytes, rounded up to 16. |
| `add_columns` | Adds each place in the columns. |
| `storage_check_columns` | Gives this for the places in the columns. |

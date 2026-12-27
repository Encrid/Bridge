# src/storage/storage_toggle.c

This file counts the rows on of a toggle, for the walks of the modules: `docs/extern/bridge_abi.h.md`, *Storage layouts*.

## The count

The count is in the header of the column, after the `uint32_t` that says where the bits are.
`count_on` adds the bits of the rows of the table, one 64-bit word at a time. It skips the bits past the last row, which a module can have left set.
A table that waits empty has no column, so it has no count.

Storage counts at three times:

1. At a barrier and after an apply, `storage_end_publish` counts each toggle of each live table, touched or not. A bit that a system writes under a read term is then right again.
2. After each level, `account_job` counts the toggles that each due system writes, in the tables of the walk of `docs/intern/storage/storage_written.h.md`.
3. After the barrier of `bridge_write`, `storage_set_toggle` counts the column of each bit it sets.

The scheduler puts a writer of a toggle and a reader of it in two levels. So each reader finds the count of what ran before it.

## Functions

| Function | Result |
| --- | --- |
| `read_word` | Gives word `i` of the bits, with the bits past `rows` cleared. |
| `count_on` | Counts the rows on of toggle `id` in table `t`, and writes the count in the header of its column. |
| `storage_count_table` | Counts each toggle of table `t`. |
| `storage_count_written` | Counts each toggle that system `s` writes, in each table that the walk of the term gives. |
| `storage_set_toggle` | Sets or clears the bit of a live entity in a toggle, counts the column, and marks it with a new tick: `docs/intern/storage/storage_stamp.c.md`. False when the entity has no such row. |

# src/storage/storage_filled.c

This file keeps, for each system, a count of its tables with rows, so that the scheduler skips an idle system with one test.

## The count

A table notes in `filled` whether its last touching barrier left a row in it.
`storage_end_publish` asks for each touched table. When `filled` turns, each system that lists the table counts one more or one less.
`list_table` and `unlist_table` add and take the table with its `filled`, so a table that comes or goes keeps the count right.
A table that a barrier frees and makes again has `filled` false at its making. The note of that barrier sets it.

So the count changes only when a table fills or empties, never for a row more or less.

## Functions

| Function | Result |
| --- | --- |
| `storage_note_filled` | Notes whether table `t` holds a row, and when that turns, changes the count of each system that lists it. |
| `storage_holds_rows` | Whether one table of a system held a row at the last barrier. A system that picks its lead reads `lead_rows`. |
| `storage_picks_lead` | Whether a system picks its lead at each barrier: `docs/intern/storage/storage_spans.c.md`, *The smallest set*. |

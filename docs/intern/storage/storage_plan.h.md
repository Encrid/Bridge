# src/storage/storage_plan.h

This header declares the plan of a move: the arrays that decide where an entity goes, as copies.
With them, storage plans the room of a move, and stays as it is.

## Why a plan writes no storage

A move that is refused changes nothing, and neither does a try.
Tables that are made and grown on storage itself must go back after it, with each part that they wrote. A part that is forgotten is a fault.
So the same code runs on copies, and the end of a plan is 1 assignment.

A test build proves it: `storage_try_moves` compares the bytes of storage before and after each try, with `docs/intern/storage/storage_sum.c.md`.

## The copies

`storage_open_plan` copies 7 arrays, and `storage_t` points at the copies until `storage_close_plan`:

- `tables` and `sets`: which tables there are, and how much room each one has.
- `hash` and `table_next`: the name of each table, and the free ids.
- `set_table`: the table of each sparse set.
- `dirty`: which tables changed.
- The gaps of the column region, with the numbers of the region.

What is not a copy, a plan does not write:

- `plans` is true. Then a table that grows gets its new place, and no value moves: `docs/intern/storage/storage_grow.h.md`. A table that goes keeps its columns.
- `stamps` and `row_stamps` are null and `system_count` is 0, so nothing marks a change and no system lists a table.

`work`, `folded`, `dest` and `changed` are the memory of each fold. They are not a part of the plan: who folds also forgets.

## Types

### storage_part_t

| Field | Content |
| --- | --- |
| `at` | Where the pointer to the array is. |
| `len` | The length of the array in bytes. |

### storage_plan_t

| Field | Content |
| --- | --- |
| `was` | The fields of `storage_t` before the plan, with the arrays of the world. |
| `space` | The column region before the plan. |
| `room` | The memory of the copies, `storage_size_plan` bytes. |

## Functions

| Function | Result |
| --- | --- |
| `storage_size_plan` | Gives the bytes of the copies, a multiple of 8. They depend on `[budget]` and on the room of the gaps, and not on the tables of now. |
| `storage_open_plan` | Makes the copies, and points storage at them. |
| `storage_close_plan` | Points storage at its own arrays again, with each number of before. |

# src/storage/storage_publish.c

This file writes what a module reads at a barrier.
It also forgets the touched tables after storage wrote for each module.
What storage writes, and when, is in `docs/intern/storage/storage_publish.h.md`, *What a barrier writes for a module*.

## The span region

Storage writes into the span region of the private memory of the module, from `spans` of the module, in this order:

1. A `bridge_query_t` for each system of the module.
2. A `bridge_list_t` for each observer.
3. `column_base`: a cell for each table id and each declared type.
4. `kept`: a cell for each declared type.
5. The spans of each system, one after the other, from a multiple of 8.
6. The ids of each system with a target term: `docs/intern/storage/storage_targets.c.md`.
7. The records of the lists of the observers.

Items 1 to 4 always fit, since no slot is given without its room: `docs/intern/abi/abi_spans.c.md`.
So `storage_publish` writes them in each case, and only claims in the test build that they fit.

A place that moved spans left is no room for the lists. If they do not fit, storage packs the spans, then writes the lists after them.
Thus a module stops only for what it reads now, and not for what it read before.

If the spans or the lists still do not fit in `spans_len` bytes, `storage_publish` gives 1, and `src/block/block_publish.c` stops the module.
Then each of them alone is whole or empty. One with no room leaves its bytes to those after it.
The first one with no room gives the text of the record.
Else `storage_publish` keeps in `spans_peak` the most bytes that a barrier wrote, from the start of the region to the end of what it wrote.

## The view of an instance that no barrier saw

A new instance can be dropped after its first call gave 0. Then its `shutdown` runs, and it can read by each slot that it got.
It must find no row of the world. What it queued never applied, so no row is its own.
At a failed reload the rows are those of the old instance, which can go on. A `shutdown` that releases what its rows hold would break it.

`unseen` of the module marks such an instance. `storage_publish` writes its view too, but as in a world with no entity:

- `tables` is 1, for id 0, and `entities` is 0.
- The counts of the slots are 0, and so are the cells of `column_base` and of `kept`.
- All else is as after a barrier: the owned ranges, the size, the write flag, the layout and the rows of access.

It is the same function for both, so what a later change adds to a view comes to both.
This view has 1 table id, so it needs no more room than the one of a barrier.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A function of its own that writes this view | It forgets what the other one writes, as the owned ranges. | None. |
| The rows of the world at that moment | A `shutdown` cannot tell them from rows of its own. | None. |
| No view, and a page that says so | Each binding needs a test for it before each query. | None. |

## Functions

| Function | Result |
| --- | --- |
| `write_once` | Writes the spans, and then the lists, also if a query had no room. Gives 1 if one of them does not fit, and `full` then names the first list, or is null for the spans. |
| `write_all` | Writes the spans and the lists. If they do not fit, writes them all again from the start. Gives 1 if they do not fit then. |
| `storage_publish` | Writes what a module reads: its `column_base`, its rows of access, its spans, its lists of ids and the lists of its observers. Gives 1 if the spans or the lists do not fit; `list` is the system or observer with no room, or null for the spans. |
| `storage_end_publish` | Copies the rows and the block of each touched table into the table directory, once, and notes whether it holds a row. Then it forgets which tables were touched, and counts the toggles of each live table. |

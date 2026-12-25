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

At a load, `check_spans` checks that items 1 to 4 fit. The count of the types can grow after it: a `find` in a phase adds a type at the next barrier.
So `storage_publish` tests them again. If items 1 to 4 pass `spans_len`, it writes nothing and gives 1.

A place that moved spans left is no room for the lists. If they do not fit, storage packs the spans, then writes the lists after them.
Thus a module stops only for what it reads now, and not for what it read before.

If the spans or the lists still do not fit in `spans_len` bytes, `storage_publish` gives 1, and `src/block/block_barrier.c` stops the module.
Else `storage_publish` keeps in `spans_peak` the most bytes that a barrier wrote, from the start of the region to the end of what it wrote.

## The lists of the observers

The list of an observer holds a `bridge_trigger_t` for each entity that triggered it since the last barrier: its id and its events.
Storage writes the lists when an observer has an entity, and when one had an entity at the last barrier.
Then a list with no entity gets a count of 0.
The records of the lists follow the spans, so storage also writes the lists when the end of the spans moved.

## Functions

| Function | Result |
| --- | --- |
| `write_list` | Writes the list of observer `q`: its messages with `storage_write_messages`, else its triggers with `storage_write_triggers`. Gives 1 if it does not fit. |
| `storage_publish_lists` | Writes the lists of ids of the systems first, then the list of each observer of a module, when the rule above asks for it. Gives 1, with the observer in `full`, if a list does not fit. |
| `write_all` | Writes the spans and the lists. If they do not fit, writes them all again from the start. Gives 1 if they do not fit then. |
| `storage_publish` | Writes what a module reads: its `column_base`, its rows of access, its spans, its lists of ids and the lists of its observers. Gives 1 if they do not fit; `list` is the system or observer with no room, or null for the cells and the spans. |
| `storage_end_publish` | Copies the rows and the block of each touched table into the table directory, once, and notes whether it holds a row. Then it forgets which tables were touched, and counts the toggles of each live table. |

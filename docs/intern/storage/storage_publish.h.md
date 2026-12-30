# src/storage/storage_publish.h

This header gives what storage writes for a module at a barrier.

## What a barrier writes for a module

A module reads 4 things that storage writes into its private memory:

- its spans,
- its `column_base`,
- the lists of its observers,
- where it reaches each type that no table keeps.

Storage writes only what changed.
It keeps a list, `dirty`, of the tables touched since it last wrote: grown, moved, made or released, or with a row more or less.
For each module, storage writes this:

| What | When storage writes it |
| --- | --- |
| `column_base` | The cells of each table whose columns moved, if the module declares a type of it. |
| The spans of the queries | The spans of each system whose list of tables changed, or that picks its lead: `docs/intern/storage/storage_spans.c.md`, *Where the spans go*. |
| The list of an observer | When it has something, or had something at the last barrier. |

A barrier at which nothing changed writes nothing, however many tables there are.
A span exists for each table that a system reads, also for a kept table with no row.

Storage writes all of it for a new record, since `src/bridge/bridge_load.c` and `src/bridge/bridge_reload.c` set `layout_moved` before its first barrier.
It writes all of it again for each module when `layout_moved` of the world is set: a module came or went, or a declaration changed.

Each place that makes such a change sets `layout_moved` itself, also where another step of the same call sets it.
These are the end of a load, a reload and an unload, and the end of a failed load.
The end of a failed reload sets it only if the old instance stopped: `docs/intern/abi/abi_alloc.c.md` tells of one that goes on.
Each declaration that a module holds is one more.
In most calls, the declaration or the release of a type sets it already. A module with no type has neither.

## Types

### publish_t

One module that storage writes for.

| Field | Content |
| --- | --- |
| `r`, `m` | The storage, and the module. |
| `cell` | Its `column_base`: `docs/extern/bridge_abi.h.md`, *Spans*. |
| `kept` | After `column_base`, a cell for each type it declared: where it reaches a component that no table keeps. |
| `stride`, `write`, `kind`, `lists` | Per type: the size in bytes, the write flag, the storage kind, and where the record of its lists is. |
| `owned` | The owned ranges of the module in the shared arena: a count, then the ranges. |
| `access` | After `owned`, the rows of access: the systems, then the observers, each a byte per declared type. |
| `tables` | How many table ids its view has: those of storage, or 1 for an instance that no barrier saw. |
| `at`, `end` | Where the next thing goes in its private memory, and where its span region ends. |
| `all` | A declaration changed, or storage never wrote for the module: storage writes each table, and not only the touched ones. |
| `again` | Storage writes each span of the module from the start, and each list of an observer again: `docs/intern/storage/storage_spans.c.md`, *Where the spans go*. |
| `full` | The name of the first system or observer whose list did not fit, or null. |

`lay_private` places these arrays in the private memory, one after another, and leaves `at` past them for the spans.

`get_slot_bytes` and `count_span_bytes` count in 64 bits. 65,536 types and as many systems have 2^32 bytes of access, which 32 bits hold as 0.
So `abi_check_spans` compares the true size with the span region before a slot is given.

No claim reaches that size. Bridge compares each new name with all names before it: those of the types of the world, and those of the subscribers of the module.
This takes about half the square of each count, and the sum of the 2 is never less than their product. So such a load makes at least 2^32 compares of texts.
The slots need 2^29 systems to pass 32 bits, and no memory holds them.

## Functions

| Function | Result |
| --- | --- |
| `storage_publish_cells` | Writes `column_base` and `kept`: `docs/intern/storage/storage_cells.c.md`, *Functions*. |
| `storage_publish_access` | Writes the rows of access at a publish of the whole module: `docs/intern/storage/storage_access.c.md`, *Functions*. |
| `storage_publish_spans` | Writes the spans of a module: `docs/intern/storage/storage_spans.c.md`, *Functions*. |
| `storage_publish_lists` | Writes the lists of ids and those of the observers: `docs/intern/storage/storage_triggers.c.md`, *Functions*. |
| `storage_write_messages` | Writes the list of a message observer: `docs/intern/storage/storage_message.c.md`, *Functions*. |
| `storage_write_triggers` | Writes the list of an observer of entity events: `docs/intern/storage/storage_triggers.c.md`. |
| `storage_match_aside` | The tables of a system, also of a parked one: `docs/intern/storage/storage_matched.c.md`, *A match aside*. |
| `storage_pick_lead` | The table of the smallest set that leads a system: `docs/intern/storage/storage_spans.c.md`, *Functions*. |
| `storage_publish_targets` | Writes the lists of ids: `docs/intern/storage/storage_targets.c.md`, *Functions*. |
| `get_slot_bytes` | How many bytes the slots of the queries and of the lists of the observers take. |
| `count_span_bytes` | How many bytes the view takes for so many systems, observers, types and tables, as a multiple of 8: `docs/intern/abi/abi_spans.c.md`. |
| `lay_private` | Lays the arrays of the capability table and the rows of access in the private memory, keeps `access_at`, and sets `at` past them. |
| `empty_slots` | Gives each query slot and each observer slot a count of 0, sets `spans_end` to 0, and puts `at` where the spans begin. |
| `has_declared` | Gives whether a module declares a type that table `t` carries, or carried before storage gave it back. False for a module that declared nothing. |

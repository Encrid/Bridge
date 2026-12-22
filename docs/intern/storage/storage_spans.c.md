# src/storage/storage_spans.c

This file writes the spans of a module: for each of its systems, one span for each table that it reads.

## A span

A span is 4 bytes, the value of `BRIDGE_SPAN_SIZE`, whatever the count of terms: the id of a table.
A span carries no column and no row count.
A module finds a column through the capability table that `src/storage/storage_cells.c` writes.
It finds the row count and the block of a table in the table directory of the shared memory: `docs/intern/block/block_layout.c.md`.

## Where the spans go

The spans of a system are one after the other, and its `bridge_query_t` says where they begin and how many there are.
They are a copy of `list` of the record of terms of the system, which holds the id of each table that it reads.
A system with no record of terms has no span. A change of rows changes no span, since a span holds no row count.

Storage keeps where it wrote the spans of each system, `span_at`, and how many spans that place holds, `span_room`.
It reads neither back from the private memory, since the module can write there.
At a barrier, storage writes the spans of a system only when the system reads other tables than it did:

1. If the new list fits in `span_room`, storage writes it in its place.
2. Else storage writes it at the end of the spans, and the end moves.
3. If the end has no room for it, storage writes the spans of each system again, from the start.
4. If they still do not fit in the span region, storage gives 1.

A system that picks its lead is written at each publish, as *The smallest set* tells.
The first publish of a module, and a publish after the layout moved, writes each system from the start.
A place that a list left stays unused until storage writes each system again.
The spans begin on an 8-byte bound, and storage rounds the end of the spans up to 8.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| One cache that equal queries share, as Unity shares it | Each system keeps its own spans and its own mark `changed`, so a shared list still needs a copy for each system: Minimal, Fast. | A profile shows many systems with equal terms. |
| A test of whether a table matches a query, as `EntityQueryMask` of Unity | A module matches by its terms, and the host matches by `bridge_match`: Minimal. | A module must test one table against a query of its own. |
| `transmute` and `join` of Bevy, a query made from other queries | A module adds a system with the terms that it needs, and a host walks any terms with `bridge_match`: Minimal. | A module must make a query at run time. |
| A group of EnTT that owns its pools, and keeps their entities in one order at the front | A table already packs each entity of one archetype in its columns, in one order: Minimal. | A system must walk the entities of several archetypes as one packed array. |
| The groups of EnTT that do not own, and the refusal of a delete in place | Bridge has no group. The list of a system already holds each table that its terms match: Minimal. | A profile shows the match of a new table against each system as a cost that matters. |

## The smallest set

A system picks its lead when one of its terms is of `STORAGE_PROBED`: `docs/intern/abi/abi_sparse.c.md`, *The lead*.
Its `list` holds the table of its first set, and its span room is 1.
At each publish, `storage_pick_lead` reads the row count of the table of each set of `BRIDGE_AND` or `STORAGE_PROBED`.
It writes the table with the fewest rows as the one span. The earliest term wins a tie.

A set with no table gives no span, since no entity carries the term.
`lead_rows` keeps whether that span holds a row, for `storage_holds_rows`.

The cost is a pass over the terms of the system at each barrier, and the visit of its module: `docs/intern/block/block_work.c.md`.
The walk then reads the fewest rows, and tests each one against each other set.

## Functions

| Function | Result |
| --- | --- |
| `storage_pick_lead` | The table of the smallest set of system `s`, or 0 when a set has no table. Notes `lead_rows`. |
| `put_spans` | Copies the table ids of system `q` of a module to `at`, or the one that `storage_pick_lead` gives, and writes where they begin. |
| `write_every_span` | Writes the spans of each system of a module from the start, and rounds their end up to 8. Gives 1 if they do not fit. |
| `move_spans` | Writes the spans of system `q` in their place, or at the end. Gives false if the end has no room for them. |
| `storage_publish_spans` | Writes the spans of each system that reads other tables or picks its lead, by the steps of *Where the spans go*. Gives 1 if they do not fit. |

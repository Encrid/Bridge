# src/storage/storage_written.h

This file walks the tables that a write term of a system can write, for the stamps and for the counts of the toggles.
`docs/intern/storage/storage_stamp.c.md` and `docs/intern/storage/storage_toggle.c.md` use it after each level.

## The tables of a term

A term of the walked entity writes the tables of the spans.
Two terms write a table that is in no span:

- a term of `BRIDGE_TARGET_AND` writes the entity that a reference names, in any table;
- in a walk of a sparse set, a term of a table or a toggle writes the entity of the row, in its own table.

For these the walk gives each live table that carries the component. The module wrote some of them, and Bridge cannot tell which.
A system whose terms match no table writes nothing, so its walk is empty.
An exclusive system can write a row and then move it off its walk with a change of its own. So once a change applied in its call, the walk of its terms is the same as that of a target term, for each layout. It can mark more than the system wrote, and never less.

A sparse set has 1 table, and a direct-indexed type has no table. The caller finds these by the type, so they walk the spans.

## Functions

| Function | Result |
| --- | --- |
| `is_apart` | Whether a term can write a table that is in no span. |
| `walk_written` | Starts the walk of the tables of term `k` of a system. |
| `next_written` | Gives the next table, or 0 at the end. |

# src/storage/storage_targets.c

This file writes, at each barrier, the ids that pass each term of a system with a target term: `docs/extern/bridge_abi.h.md`, *Target terms*.

## The list

Storage walks the tables that the system matches, or the smallest set that leads it, row by row, in their order.
A row passes when each term that a table cannot answer passes:

- each sparse term, of `BRIDGE_AND` or of `BRIDGE_NOT`;
- each other term of `BRIDGE_NOT`, for a row of a sparse set, since its table has only the type of the set;
- a target term, by the field of the term it follows, read from the value of the row.

`storage_has_type` of `src/storage/storage_holders.c` tells whether the row or the target carries the component. A target that is gone carries nothing.
Toggle bits are not tested: a system writes them between barriers.

The ids go from `at` of the publish, which is on a bound of 8. The query slot of the system says how many and where.
`lead_rows` keeps whether the list holds an id, for `BRIDGE_IDLE_SKIP`.
The module of such a system stays on the work list, so each barrier writes the list again: `docs/intern/block/block_work.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `follows_to` | Whether the target of target term `i` carries its component, for the row under test. |
| `passes` | Whether the row under test passes the target terms, and the terms that its table does not answer. |
| `list_table` | Writes the id of each row of table `t` that passes, and counts them. Gives 1 when the end of the region has no room. |
| `list_query` | Writes the list of system `q`, from the tables it matches or the set that leads it. If it does not fit, gives its place back to the next one, and gives 1. |
| `storage_publish_targets` | Writes the list of each system of a module that has a target term. A system whose ids find no room does not end the walk. The result is 1 then, and `full` names the first such system. |

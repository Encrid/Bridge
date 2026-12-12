# src/storage/storage_match.c

This file walks a query of the host, and gives the entities that pass its terms.
`docs/intern/bridge/bridge_match.c.md` checks the query first, so each term names a type that the walk can test.

## The walk

`pick_lead` chooses the walk by the rules of a system: `docs/extern/bridge_abi.h.md`, *bridge_term_t*.
A term of `BRIDGE_AND` of a table or a toggle, or a term of `BRIDGE_OR`, makes the walk one of tables: `WALK_TABLES`.
Else the And term whose set holds the fewest rows leads, the earlier one on a tie. A set with no table gives 0, which walks nothing.
A query with no term of `BRIDGE_AND` walks the tables too.

A walk of tables takes each table by id, but the tables of the sets. A table that closed holds no row, so it adds nothing.
`take_table` tests each row with `passes`, and writes the id while `out` has room. It counts each row that passes.

## The test of a row

`passes` asks `storage_has_type` for each term, so a table, a set and a toggle answer with one rule.
A term of `BRIDGE_AND` needs the type, and a term of `BRIDGE_NOT` needs its absence. A term of `BRIDGE_OPTIONAL` asks nothing.
A group of `BRIDGE_OR` owes a member from its first term, until a member is carried. A group still owed fails the row, as `terms_match` fails a table.
No bit of a toggle is tested, as for a system.

## Constants

| Constant | Value |
| --- | --- |
| `WALK_TABLES` | `UINT32_MAX`: what `pick_lead` gives for a walk of tables. No table has that id. |

## Functions

| Function | Result |
| --- | --- |
| `get_type` | The storage type of a term, by its index in the list. |
| `passes` | Whether the entity passes each term of the query. |
| `pick_lead` | The table of the set that leads, 0 for a set with no table, or `WALK_TABLES`. |
| `take_table` | Tests each row of a table, and writes and counts the ids that pass. |
| `storage_match` | Walks the query, and gives how many entities pass. |

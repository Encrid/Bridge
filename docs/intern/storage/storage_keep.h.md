# src/storage/storage_keep.h

This header keeps the list of the empty tables, which storage frees by age: `docs/extern/bridge.h.md`, *The empty tables*.

## The list

The list holds each table that ended a barrier with no row, in the order that they emptied. `keep_head` is the oldest.
Each table of the list has `kept`, and `emptied` holds the barrier that emptied it.
A table that a change picks leaves the list in `make_table`, and a table that grows leaves it in `grow_table`.
Thus no table of the list has a row.

A table that enters the list gives back its block of columns, and makes its columns 0. It keeps its id, its set, its place in the hash and its matches.
A table that waited `table_keep` barriers, the barrier that emptied it included, is aged.
Since the tables enter in the order of the barriers, the aged tables are at the head of the list.

## Constants

| Constant | Value |
| --- | --- |
| `KEEP_GIVES` | True. The test build `bridge-cut-keep` sets only `BRIDGE_CUT_KEEP_BLOCK`, which makes it false: a table that enters the list then gives no bytes back to `[budget] columns`. With it, the case of the kept block in `storage-cut` fails. A package cannot hold it: `docs/intern/abi/abi_declare.h.md`. |

## Functions

| Function | Result |
| --- | --- |
| `storage_unkeep_table` | Takes table `t` out of the list: `docs/intern/storage/storage_keep.c.md`, *Functions*. |
| `keep_table` | Gives back the block of an empty table, and puts it at the end of the list. |
| `is_aged` | Whether table `t` of the list waited `table_keep` barriers. |
| `find_oldest_kept` | Gives the oldest table of the list that is the table of an archetype, or 0. |

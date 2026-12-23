# src/storage/storage_listed.h

This header puts a table in the list of each system that reads it, and takes it out.

Each system has a list of the tables that it reads, and `pos` for each table.
Each list is in the order of the table ids. A new table goes in its place, and the tables after a table that leaves move 1 place down.
So a list depends only on the tables that exist, and not on their history.
A system that a refused reload takes out and puts back gets the same list.
The order is state, since a system walks its rows in it: `docs/intern/storage/storage_image_systems.c.md`.

Each change of a list marks the system `changed`, so storage writes the spans of that system again: `docs/intern/storage/storage_spans.c.md`, *Where the spans go*.

## Functions

| Function | Result |
| --- | --- |
| `place_table` | Puts table `t` in its place in the list of one system. |
| `list_table` | Puts table `t` in the list of each system that reads it, and counts it among the filled ones if it holds a row. |
| `take_out` | Takes table `t` out of the list of one system. |
| `unlist_table` | Takes table `t` out of the list of each system, and out of its filled ones. |

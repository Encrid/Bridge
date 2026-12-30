# src/storage/storage_cells.c

This file writes the `column_base` of a module, and the per-table and per-type cells of its capability table.
A module reads them as `docs/extern/bridge_abi.h.md`, *Spans*, tells.

## The cells

`column_base` has a row for each table id, 0 included, and a cell in each row for each type that the module declared.
The cells of a row are in the order the module declared the types.
A cell holds what `get_handed` gives for the column: its offset from the shared base, 0 for no column, `BRIDGE_CARRIED`, or `BRIDGE_EMPTY_COLUMN`.
A kept table gave its block back, so storage holds 0 for each of its columns. Its cells hold `BRIDGE_EMPTY_COLUMN`, since the table still carries the types. A tag that is not toggled holds `BRIDGE_CARRIED`.

A table that was given back carries no type, so each of its cells is 0. Its id can go to a set that this module declares nothing of, and no barrier then writes them.

After `column_base`, `kept` has a cell for each type that the module declared.
It tells where the module reaches a component that no table keeps:

| Layout | The cell of `kept` |
| --- | --- |
| A sparse set | Where the index of the set for modules begins: a cell for each entity. |
| Direct-indexed | Where its cells begin, after the 16 bytes before them. |
| A singleton with a value | Where its value is, or `BRIDGE_CARRIED` for a tag. |
| A table, a toggle, or a singleton with no value | 0. |

`write_slots` fills a cell per type: the `kept` cell, the size in `stride`, the write flag, and the storage layout in `kind`.
The write flag is 0 for a type that holds references, since only an attach may change one.

## What it writes

When `all` of the publish is set, storage writes the header of the module with `block_write_header` of `src/block/block_module.c`.
It then zeroes the cells, writes each live table, and fills the per-type cells.
With `unseen` of the module, it leaves out the tables, and `kept` holds 0.

Otherwise it writes the row of each touched table that has `reshaped` set, and only for a module that declares a type of the table.
`has_declared` of `src/storage/storage_publish.h` tells it, with the set of the table and the second set of `writable`.
A table that storage gave back keeps its set until it opens again.
So each module that declared one of its types gets a row of zeros.
A change of rows alone writes no cell: the table directory holds the rows.

## Functions

| Function | Result |
| --- | --- |
| `write_cells` | Writes the `column_base` row of table `t`, with its row count and its block. |
| `get_kept` | Gives where a module reaches a component that no table keeps, as the table above says. |
| `write_slots` | Fills the per-type cells: `kept`, `stride`, the write flag, and `kind`. |
| `write_every_cell` | Writes the header and the whole capability table of a module. |
| `storage_publish_cells` | Writes the `column_base` of a module: each table when `all` is set, and otherwise the reshaped tables of which it declares a type. |

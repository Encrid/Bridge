# src/storage/storage_list_cells.c

This file makes the block of the list cells of a type: `docs/intern/storage/storage_list.h.md`.

## The cells

At `declare`, a type with lists takes one block of the column region, with `pad_column` of its size.
The block holds the record, the fields, then a cell for each holder and each list: `docs/extern/bridge_abi.h.md`, *The cells of a list*.
A singleton has one holder, and each other layout one for each entity index.

The block is zero at first, so each cell says: the items in the row, with no room.
A value that goes sets its cells to zero. So a cell of a holder with no value is always zero, and names no old block.
`list_record` and `list_len` of the type keep where the block is. The span region gives it to each module: `lists` of the header.

The restore of an image takes the block with its place in the image, and writes the record and the fields with the same function.

## Functions

| Function | Result |
| --- | --- |
| `storage_take_list_cells` | Takes the block of the cells of a type with lists. False when `[budget] columns` has no room: the block is longer than the region, or no gap fits it. |
| `storage_put_record` | Writes the count, the offset of the cells and the fields of the lists of a type into its block. Does nothing for a type with no list. |

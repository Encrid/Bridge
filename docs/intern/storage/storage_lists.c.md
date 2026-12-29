# src/storage/storage_lists.c

This file keeps the list fields of a type, and marks the blocks of a value: `docs/intern/storage/storage_list.h.md`.

## The fields

`abi_make_type` hands the list of the fields to the type, which owns it from then on.
Each entry is a `storage_list_t`: the offset of the head, the size of an item, and the room in the row. A string has no room.
`list_types` counts the types with lists, so a barrier with none skips each walk of them.

## The cells

At `declare`, a type with lists takes one block of the column region, with `pad_column` of its size.
The block holds the record, the fields, then a cell for each holder and each list: `docs/extern/bridge_abi.h.md`, *The cells of a list*.
A singleton has one holder, and each other layout one for each entity index.

The block is zero at first, so each cell says: the items in the row, with no room.
A value that goes sets its cells to zero. So a cell of a holder with no value is always zero, and names no old block.
`list_record` and `list_len` of the type keep where the block is. The span region gives it to each module: `lists` of the header.

## Functions

| Function | Result |
| --- | --- |
| `storage_take_list_cells` | Takes the block of the cells of a type with lists. False when `[budget] columns` has no room: the block is longer than the region, or no gap fits it. |
| `storage_set_lists` | Gives the list of the fields to a type, and writes its record and its fields into its block. |
| `storage_find_list` | The list field whose head is at `at`. Each caller gives an offset of a list: `resize` checks it, and a reload keeps each list. |
| `storage_forget_fields` | Frees the lists of fields of a type that goes, marks each of its blocks, and frees the block of its cells. A type that is not made has that block before it has its lists. |
| `storage_doom_lists` | Marks the block of each list of an entity whose cell has an `at` that is not 0, and sets each cell to zero. Stamps the list cells of the type. Each caller gives an entity that holds the type: the barrier marks before it moves the rows. |

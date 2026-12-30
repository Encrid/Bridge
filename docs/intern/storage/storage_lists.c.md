# src/storage/storage_lists.c

This file keeps the list fields of a type, and marks the blocks of a value: `docs/intern/storage/storage_list.h.md`.

## The fields

`abi_make_type` hands the list of the fields to the type, which owns it from then on.
Each entry is a `storage_list_t`: the offset of the head, the size of an item, and the room in the row. A string has no room.
`list_types` counts the types with lists, so a barrier with none skips each walk of them.

## Functions

| Function | Result |
| --- | --- |
| `storage_set_lists` | Gives the list of the fields to a type, and writes its record. |
| `storage_find_list` | The list field whose head is at `at`. Each caller gives an offset of a list: `resize` checks it, and a reload keeps each list. |
| `storage_forget_fields` | Frees the lists of fields of a type that goes, marks each of its blocks, and frees the block of its cells. A type that is not made has that block before it has its lists. |
| `storage_doom_lists` | Marks the block of each list of an entity whose cell has an `at` that is not 0, and sets each cell to zero. Stamps the list cells of the type. Each caller gives an entity that holds the type: the barrier marks before it moves the rows. |

# src/storage/storage_lists.c

This file keeps the list fields of a type, and marks the blocks of a value: `docs/intern/storage/storage_list.h.md`.

## The fields

`abi_make_type` hands the list of the fields to the type, which owns it from then on.
Each entry is a `storage_list_t`: the offset of the head, the size of an item, and the room in the row. A string has no room.
`list_types` counts the types with lists, so a barrier with none skips each walk of them.

## Functions

| Function | Result |
| --- | --- |
| `storage_set_lists` | Gives the list of the fields to a type. |
| `storage_find_list` | The list field whose head is at `at`. `resize` checked at its call that the type has one there. |
| `storage_forget_fields` | Frees the lists of fields of a type that goes, and marks each of its blocks. |
| `storage_doom_lists` | Marks the block of each list of a value whose `at` is not 0, when that value owns it. Each caller gives a value that exists: the barrier marks before it moves the rows. |

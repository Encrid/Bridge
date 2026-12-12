# src/storage/storage_convert_lists.c

When a reload replaces a type, this file carries the cells of the lists of each value to the new type.
`storage_convert` calls it for each entity that keeps the type: `docs/intern/storage/storage_convert.c.md`.

The cell of a list is at the offset of the list in the type. A reload can move the list, so the runs of the move give its new offset.
A list that the new type keeps gets the cell of the old one. The items in the heap stay where they are.

## Functions

| Function | Result |
| --- | --- |
| `map_offset` | The offset in the new type of a byte of the old one, by the runs of the move. `UINT32_MAX` for a byte that no run carries. |
| `find_list_at` | The list of a type whose head is at an offset. `list_count` for none. |
| `storage_carry_cells` | Copies the cell of each list of an entity from the old type to the new one. |

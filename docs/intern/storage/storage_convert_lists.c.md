# src/storage/storage_convert_lists.c

When a reload replaces a type, this file carries the cells of the lists of each value to the new type.
`storage_convert` calls it for each entity that keeps the type: `docs/intern/storage/storage_convert.c.md`.

The cell of a list is at the offset of the list in the type. A reload can move the list, so the runs of the move give its new offset.
The new type keeps each list, since a reload refuses a type that drops one: `docs/intern/abi/abi_relay_lists.c.md`.
So a run carries the head of each list, and the new list gets the cell of the old one. The items in the heap stay where they are.

## Functions

| Function | Result |
| --- | --- |
| `map_offset` | The offset in the new type of a byte of the old one, by the run of the move that carries it. Each caller gives a byte that a run carries. A byte before a run wraps past its `len` in unsigned math, so one test skips the run. |
| `storage_carry_cells` | Copies the cell of each list of an entity from the old type to the new one. Stamps the list cells of the new type. |

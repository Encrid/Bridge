# src/storage/storage_convert_lists.c

When a reload replaces a type, this file carries the cells of the lists of each value to the new type.
`storage_convert` calls it for each entity that keeps the type: `docs/intern/storage/storage_convert.c.md`.

The cell of a list is at the offset of the list in the type. A reload can move the list, so the runs of the move give its new offset.
The new type keeps each list, since a reload refuses a type that drops one: `docs/intern/abi/abi_relay_lists.c.md`.
So a run carries the head of each list, and the new list gets the cell of the old one. The items in the heap stay where they are.

A list that the old type did not have is empty, and its cell gets the room of the field. So a system can fill it in the row with no `resize`.
It takes no block, so a full heap refuses no reload. The cells of all lists of the new type were taken at its declaration, which is refused with no room for them.

The cells of a singleton are those of index 0. When a type of an entity becomes a singleton, its cells go from the index of the entity to index 0.
The owner of a block follows from the same index, `carrier_of`: `docs/intern/storage/storage_inside.h.md`.
The blocks get their new type and owner in 1 pass over the heap, after all entities. A search of each block costs about 10 % of a reload with 100,000 lists.

## Functions

| Function | Result |
| --- | --- |
| `map_offset` | The offset in the new type of a byte of the old one, by the run of the move that carries it. Each caller gives a byte that a run carries. A byte before a run wraps past its `len` in unsigned math, so one test skips the run. |
| `storage_carry_cells` | Gives each list of the new type its room, then copies the cell of each list of the entity at `index` from the old type. Stamps the list cells of the new type. |
| `storage_carry_blocks` | Gives each block of the old type of a move to the new type, with the owner that its cells have now. Counts an edit of the heap. |

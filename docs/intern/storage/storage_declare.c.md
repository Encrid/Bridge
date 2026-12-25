# src/storage/storage_declare.c

This file declares a type: it gives the type its number, its slot if no table keeps it, and its block if it needs one.
The storage layouts are in `docs/extern/bridge_abi.h.md`, *Storage layouts*.

## A declare

The type takes the lowest free id.
A type of a sparse set takes the first free slot of the sparse sets, and a direct-indexed type the first free slot of those.
The declarer asked first how many are left, so a slot is free.
After a seed, a type takes the id and the slot of its name when they are free: `docs/intern/storage/storage_seeded.c.md`.

A direct-indexed type and a singleton take a block from the column region, made zero.
That block is the one thing that a `declare` takes from `[budget] columns`:

| Layout | The block |
| --- | --- |
| Direct-indexed | 16 bytes, then a cell for each of `[budget] entities`. The first 4 bytes hold the offset of its bits for modules. |
| A singleton | Its one value. A tag counts as 1 byte, so the block is never empty. |

The length of each block is rounded up to a multiple of 16.
A direct-indexed type makes its bits and their copy for modules 0.
If the column region has no room for the block, or the block is longer than `INT32_MAX`, `storage_declare` gives `nullptr`.

Each new type starts with `get_old_stamp`, whatever stamp its id held before. So 2 equal worlds that declare a type have equal images.

## Functions

| Function | Result |
| --- | --- |
| `find_slot` | Gives a free slot for a type of a sparse set or a direct-indexed type, and 0 for any other. |
| `take_zeroed` | Takes `want` bytes of the column region, made zero. Gives `nullptr` if there is no room. |
| `take_cells` | Takes the block that a direct-indexed type or a singleton needs. Gives false if `[budget] columns` has no room for it. |
| `file_type` | Counts a declared type where its layout is counted: the sparse sets, the direct-indexed types, or `in_table`. It also counts the types kept apart and the tags. It stamps both slots of the cells, and gives the first stamp. |
| `storage_declare` | Declares a type of a shape: `size` bytes, kept in the layout `kept`, with `lists` lists. Takes its block, then the block of its cells. Gives the record of the type, or `nullptr` if a block has no room, with nothing kept. |

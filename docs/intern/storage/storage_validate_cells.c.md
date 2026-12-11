# src/storage/storage_validate_cells.c

This file hashes the cells that no table keeps, for `validate`: those of the direct-indexed types and of the singletons.
`docs/intern/storage/storage_validate.c.md` hashes the columns of the tables, sparse sets included.

## The hash

Each direct-indexed type and each singleton keeps its cells in one block of the shared memory: `cells` and `cells_len` of its type.
`storage_validate_cells` hashes the whole block, and keeps the hash in `cell_hash` of the type.
A hash that differs from the last one names the type to the caller, as a column that changed does.
The block holds the bits of a direct-indexed type too. A barrier changes them, and the baseline after it hashes them again.

## Functions

| Function | Result |
| --- | --- |
| `storage_validate_cells` | Calls `fn` for each direct-indexed type or singleton whose block changed since the last check. |

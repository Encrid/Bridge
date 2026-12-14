# src/storage/storage_restore_lists.c

This file reads the value of a singleton and the list cells of a type, for `docs/intern/storage/storage_restore_cells.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `storage_restore_one` | Reads the flag of a singleton, and its value when the flag is set. |
| `storage_restore_lists` | Reads the list cells of each holder up to `high`, and sets the cells past them to zero. |

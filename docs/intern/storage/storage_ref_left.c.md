# src/storage/storage_ref_left.c

This file clears the fields of a doomed holder that stays.

A doomed holder that would become a husk stays as it was when `tables` or `columns` has no room for the husk.
Its fields of clear were left for the round that destroys it: `docs/intern/storage/storage_ref_close.c.md`, *Why before*.
So the end of that round makes each of them 0 that names a dead entity.

## Functions

| Function | Result |
| --- | --- |
| `clear_type` | Clears the fields of one type of a holder, and stamps the column when a field changed. |
| `clear_holder` | Calls `clear_type` for each type that the holder carries. |
| `storage_clear_left` | Clears the fields of each holder that the round dropped. |

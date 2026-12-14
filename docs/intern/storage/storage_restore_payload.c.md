# src/storage/storage_restore_payload.c

This file checks the value of a queued change, for `docs/intern/storage/storage_restore_change.c.md`.

## The checks

A clone must give each new entity an id below `high`.
A resize must name a list of its type, and its room must fit in `[budget] heap`.
The items of each list of an attach must be inside the value, after the bytes of the type. A list with no items must fit its room in the row.

## Functions

| Function | Result |
| --- | --- |
| `is_lists_fit` | Tells if the items of each list of an attach are inside the value. |
| `is_resize_fit` | Tells if a resize names a list and a room that fits the heap. |
| `is_clone_fit` | Tells if each new id of a clone is below `high`. |
| `storage_check_payload` | Checks the value of a change by its op. |

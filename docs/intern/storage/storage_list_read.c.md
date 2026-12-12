# src/storage/storage_list_read.c

This file answers `bridge_read_list`: a host asks for a list by its entity, its type and its field.
The cell of the list gives where its items are.

## Functions

| Function | Result |
| --- | --- |
| `storage_read_list` | The count of the list, bounded by its room. It writes into a `storage_list_view_t` a pointer to its items, and their room. -1 for an entity that does not hold the type, or a field that is no list. |

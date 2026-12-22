# src/storage/storage_write.h

This header writes the values that the changes carry, and applies each `resize` and `send`.
A value with lists goes through `storage_put_value`, which places its items: `docs/intern/storage/storage_list_put.c.md`.
The barrier writes them at its fifth step, after each changed entity moved to its table: `docs/intern/storage/storage_apply.c.md`, *The steps of a barrier*.

## Functions

| Function | Result |
| --- | --- |
| `is_written` | Gives whether a change is an attach whose value storage writes. The barrier changed its entity, did not destroy it or leave it as it was, and the id has its generation. |
| `write_value` | Passes over a change of `CHANGE_SKIPPED` or `CHANGE_CLONE`. It never gets a resize, which `apply_change` takes first. Writes the value of each other change where its entity has the type. For an entity left as it was, it counts the change for the module. `left[0]` counts for want of a table, `left[1]` for want of columns, and `left[2]` for want of references. |
| `is_written_id` | Gives whether an id names a live entity that this barrier did not destroy, with its generation. |
| `apply_resize` | Applies a resize with `storage_resize`, and counts it in `skipped` when its id is dead: destroyed, of another generation, or past the index. A list with no block counts in `left[3]`. |
| `apply_change` | Applies a resize with `apply_resize`, a send with `storage_send`, and writes each other change with `write_value`. A list with no block counts in `left[3]`, and a message with no room in `left[4]`. |

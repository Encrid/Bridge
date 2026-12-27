# src/storage/storage_write.h

This header writes the values that the changes carry, and applies each `resize` and `send`.
A value with lists goes through `storage_put_value`, which places its items: `docs/intern/storage/storage_list_put.c.md`.
The barrier writes them at its fifth step, after each changed entity moved to its table: `docs/intern/storage/storage_apply.c.md`, *The steps of a barrier*.

## Functions

| Function | Result |
| --- | --- |
| `is_written` | Gives whether storage writes for a change of an entity. The barrier changed its entity, did not destroy it or leave it as it was, and the id has its generation. |
| `write_value` | Passes over a change of `CHANGE_SKIPPED` or `CHANGE_CLONE`. It never gets a resize, which `apply_change` takes first. Writes the value of each other change where its entity has the type. For a detach of a toggle that the entity still has, it turns the row on: an attach of the same barrier gave it again. For an entity left as it was, it counts the change for the module. `left[0]` counts for want of a table, `left[1]` for want of columns, and `left[2]` for want of references. |
| `count_dropped` | Counts a change of an entity that this barrier could not place, in the `left` of the budget that it lacked. Such an entity lives, so its change does not count in `skipped`. `write_value` and `apply_resize` both call it. |
| `apply_resize` | Applies a resize with `storage_resize`. A resize of an entity left as it was counts in `left`, through `count_dropped`. Else it counts in `skipped` when its id is dead (destroyed, of another generation, or past the index). An entity that this barrier destroyed is dead by then, since the barrier places each entity before it writes. Its `skipped` takes no resize that sits in the queue before `list_from`: `docs/intern/storage/storage_change.h.md`. A list with no block counts in `left[3]`. |
| `apply_change` | Applies a resize with `apply_resize`, a send with `storage_send`, and writes each other change with `write_value`. A list with no block counts in `left[3]`, and a message with no room in `left[4]`. |

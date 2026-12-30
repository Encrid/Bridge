# src/storage/storage_list.h

This header gives what storage does with the lists of a value.

## Types

| Type | Content |
| --- | --- |
| `list_at_t` | Where a value lies: `r`, the storage, `value`, its offset in the shared memory, and `who`, the owner of its blocks. |
| `list_head_t` | A list as storage sees it: `at` and `room` from its cell, and `count` from the row, bounded by `room`. |

`ITEMS` is the size of a head, 8 bytes: the items in the row follow it.
The row keeps `count` only. `at` and `room` lie in the cell of the list, by the index of the owner: `docs/extern/bridge_abi.h.md`, *The cells of a list*.

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `get_list_cell` | Here | The cell of list `k` of an entity index, in the record of the lists of a type. |
| `cell_of` | Here | The cell of a list with a block of `room` items. With no block, `room` is that of the field. |
| `read_head` | Here | The head of a list of a value: its cell, and `count` of the row bounded by `room`. |
| `write_head` | Here | Writes `at` 0 and `count` in the row, and `at` and `room` in the cell. Stamps the list cells of the type. |
| `owner_of` | Here | The owner of a block: an entity id and a type. |
| `storage_clear_rest` | `src/storage/storage_list_put.c` | Writes 0 in the end of a block that no item fills: `docs/intern/storage/storage_list_put.c.md`, *Functions*. |
| `storage_place_items` | `src/storage/storage_list_put.c` | Places the items of one list: `docs/intern/storage/storage_list_put.c.md`, *Functions*. |
| `storage_put_lists` | `src/storage/storage_list_put.c` | Places the lists of a queued value. |
| `storage_doom_lists` | `src/storage/storage_lists.c` | Marks the blocks of a value: `docs/intern/storage/storage_lists.c.md`, *Functions*. |
| `storage_carry_cells` | `src/storage/storage_convert_lists.c` | Carries the cells of a value whose type is replaced: `docs/intern/storage/storage_convert_lists.c.md`. |
| `storage_carry_blocks` | `src/storage/storage_convert_lists.c` | Gives the blocks of a replaced type to the new one. |
| `storage_doom_gone` | `src/storage/storage_list_gone.c` | Marks the blocks of the types an entity loses: `docs/intern/storage/storage_list_gone.c.md`, *Functions*. |
| `storage_doom_changed` | `src/storage/storage_list_gone.c` | Does it for each changed entity of the barrier. |
| `storage_doom_type` | `src/storage/storage_list_gone.c` | Marks each block that a type owns: `docs/intern/storage/storage_list_gone.c.md`, *Functions*. |
| `storage_put_value` | `src/storage/storage_list_put.c` | Writes a value with lists over the old one. |
| `storage_copy_lists` | `src/storage/storage_list_put.c` | Gives a clone blocks of its own. |
| `storage_resize` | `src/storage/storage_list_resize.c` | Applies a `resize`: `docs/intern/storage/storage_list_resize.c.md`, *Functions*. |
| `storage_resize_gone` | `src/storage/storage_list_resize.c` | Tells a resize whose entity went: `docs/intern/storage/storage_list_resize.c.md`, *Functions*. |
| `storage_send` | `src/storage/storage_message.c` | Applies a `send`: `docs/intern/storage/storage_message.c.md`, *Functions*. |
| `storage_drop_messages` | `src/storage/storage_message_gone.c` | Drops the messages of a type that goes: `docs/intern/storage/storage_message_gone.c.md`. |

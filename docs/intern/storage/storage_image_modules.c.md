# src/storage/storage_image_modules.c

This file writes the modules, the section 9 of an image: `docs/intern/storage/storage_image.h.md`.
Each module comes in the order of `modules`, then each of its workers.

## A module

| Part | Content |
| --- | --- |
| Flags | Bit 0 `working`, bit 2 stopped, bit 3 `ids_short`, bit 4 `changed_now`. Bit 1 is 0. |
| Counts | `renewed`, `turn` and `failures`. |
| Spawn block | `id_count`, `id_next`, then each id of the block. |
| Queue | `queue_len` and `mark_count`, each mark, then each change. |

A barrier runs at most `observer_passes` passes. So the changes of the last pass can wait in a queue until the next call.
A change puts its id, the storage id of its type, its size, its op and its value, padded to 8 bytes.
A destroy has no type, so it puts `UINT32_MAX`. The image holds no pointer of the queue.

## What stays out

`had_triggers` tells if the spans of a module held lists at the last publish. It is a fact of the spans, not of the state.
An apply publishes the whole world again, which writes each list. So the image and the checksum leave it out.

## Functions

| Function | Result |
| --- | --- |
| `put_change` | Puts one change of a queue. |
| `put_queue` | Puts the marks and the changes of a queue. |
| `put_flags` | Puts the flags and the counts of a module. |
| `put_module` | Puts one module or worker. |
| `storage_image_modules` | Puts the section 9. |

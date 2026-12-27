# src/storage/storage_clone.h

This header holds the group of one clone change, and the helpers of its copy.

## The group

| Field | Content |
| --- | --- |
| `m` | The module that queued the change. |
| `pairs` | The pairs of the change in the queue: a source id, then its new id, 8 bytes each. |
| `count` | How many pairs. |
| `word` | The word of type bits that the copy walks. |

## Functions

| Function | Result |
| --- | --- |
| `map_id` | The new id of the first pair whose source is `id`, or `id` when no pair names it. |
| `copy_bit` | Copies the toggle bit of a type from the row of one entity to the row of another. |
| `is_chained` | Whether the source of a copy is a copy of the same barrier. |
| `storage_place_group` | Places each copy of a group, and copies its values: `docs/intern/storage/storage_clone.c.md`. |

# src/storage/storage_image_shape.c

This file gives the hash of the shape of a world, for the header of an image: `docs/intern/storage/storage_image.h.md`.
Two worlds with the same hash have the same kinds, the same systems, the same budget and the same knobs.
An apply refuses an image whose shape differs from the world.

## What the hash covers

| Part | Content |
| --- | --- |
| Version | `IMAGE_VERSION`. |
| Kinds | The modules and the types by storage id: `docs/intern/storage/storage_image_manifest.c.md`. |
| Systems | The count of the systems and the sum of the hashes of their full names. |
| Budget | Each limit of `[budget]` that sizes a region or a list. |
| Knobs | `observer_passes`, `table_growth`, `table_hash_fill`, `table_retry`, `table_keep` and `track_changes`. |
| Ranges | The module, the first id and the end of each id range. |
| Order | The names of the phases, the names of `[order]` and its pairs. |

Each knob changes what a run does with the same state, so a peer with another knob would part from the world.
The sum leaves out the order of the systems, since an apply sorts the systems as the image lists them.

The hash of the shape starts from `IMAGE_SHAPE_BASIS`, which is not the usual start value of FNV-1a.
No page of `docs/extern` tells how the shape is hashed, so the value stays.

## Functions

| Function | Result |
| --- | --- |
| `put_budget` | Puts each limit of the budget. |
| `put_knobs` | Puts the knobs and the id ranges. |
| `put_order` | Puts the phases and the pairs of `[order]`. |
| `put_systems` | Puts the count of the systems and the sum of the hashes of their names. |
| `storage_image_shape` | Gives the hash of the shape: FNV-1a from `IMAGE_SHAPE_BASIS`, a start value of its own. |

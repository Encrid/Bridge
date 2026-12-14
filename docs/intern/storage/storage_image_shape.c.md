# src/storage/storage_image_shape.c

This file gives the hash of the shape of a world, for the header of an image: `docs/intern/storage/storage_image.h.md`.
Two worlds with the same hash have the same manifest, the same budget and the same knobs.
An apply refuses an image whose shape differs from the world.

## What the hash covers

| Part | Content |
| --- | --- |
| Version | `IMAGE_VERSION`. |
| Manifest | The modules, the types by storage id and the systems: `docs/intern/storage/storage_image_manifest.c.md`. |
| Budget | Each limit of `[budget]` that sizes a region or a list. |
| Knobs | `observer_passes`, `table_growth`, `table_hash_fill`, `table_retry`, `table_keep` and `track_changes`. |
| Ranges | The module, the first id and the end of each id range. |
| Order | The names of the phases, the names of `[order]` and its pairs. |

Each knob changes what a run does with the same state, so a peer with another knob would part from the world.

## Functions

| Function | Result |
| --- | --- |
| `put_budget` | Puts each limit of the budget. |
| `put_knobs` | Puts the knobs and the id ranges. |
| `put_order` | Puts the phases and the pairs of `[order]`. |
| `storage_image_shape` | Gives the FNV-1a hash of the shape. |

# src/storage/storage_image_manifest.c

This file writes the manifest, the section 1 of an image: `docs/intern/storage/storage_image.h.md`.
The manifest tells a peer that joins the world how to build the same shape.

## The parts

| Part | Content |
| --- | --- |
| Modules | The count, then each module in the order of `modules`: its identity and its count of slices. |
| Types | The count, then each type of `listed` by storage id. A type puts its id, its slot, its storage, its size, its fingerprint and its name. |
| Systems | The count, then the full name of each entry of `systems`, in its order. |
| Found types | For each module, `found_count` and `asked_count`, then the storage id of each type of these slots, then of each asked type, in their order. |

A storage id and a slot depend on the history of the world.
The order of `systems` depends on it too, since a reload puts the systems of the new module last.
The jobs of a level run in that order, so an apply gives the systems of the world that order.

A module can find a type in 1 world before it finds it in another one, so the shape leaves the found types out.
The part is the last one, so an image of a version of Bridge without it ends there, and the reader can tell so.
An observer can ask for a type after the barrier made its slots, so a take can meet an ask that waits. The peer must make that slot at the same barrier.
A module that found nothing costs 8 bytes in each delta.

## Functions

| Function | Result |
| --- | --- |
| `put_modules` | Puts each module with its identity and its slices. |
| `put_id` | Puts the type of `listed` at one storage id, if there is one. |
| `put_systems` | Puts the full name of each system. |
| `storage_image_kinds` | Puts the modules and each type of `listed`, in the order of the storage ids. The shape hashes them too. |
| `storage_image_manifest` | Puts the four parts. `storage_image_found` puts the last one: `docs/intern/storage/storage_image_modules.c.md`. |

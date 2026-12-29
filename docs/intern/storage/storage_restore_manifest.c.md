# src/storage/storage_restore_manifest.c

This file reads section 1 of an image, which holds the manifest: `docs/intern/storage/storage_image_manifest.c.md`.

## The checks

The modules must be the modules of the world, in the same order and with the same split.
Each type must have the same id, slot, storage, size, fingerprint and name as in the world.
When a type differs, the read goes back to the first type, and `storage_say_moved` gives the reason: `docs/intern/storage/storage_say_moved.c.md`.
A peer that loads its modules in another order gets other ids, and this reason tells it so: `docs/extern/bridge.h.md`, *bridge_seed_image*.

## From a storage id to a type

`storage_find_declared` follows `declared` of the storage type at that id, and walks no list.
A storage type and its record live equally long. `abi_make_type` makes the two together, and `module_delete_type` ends them together: `docs/intern/module/module_types.c.md`.
If a later change ends one of them alone, `declared` leads to freed memory.

## Functions

| Function | Result |
| --- | --- |
| `storage_read_modules` | Checks the identity and the split of each module. An apply of a delta calls it first too: `docs/intern/storage/storage_delta.c.md`. |
| `storage_is_kind` | Reads one type of the image, and tells if it is a type of the world. |
| `read_types` | Checks each type of the image against those of the world, by their storage ids. |
| `storage_find_declared` | Gives the type of the world at a storage id, or null. |
| `storage_restore_manifest` | Checks the modules and the types, then calls `storage_restore_order` for the systems and `storage_restore_found` for the found types. |

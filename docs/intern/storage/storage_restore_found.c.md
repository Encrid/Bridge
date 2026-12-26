# src/storage/storage_restore_found.c

This file reads the found types of each module, the last part of the manifest: `docs/intern/storage/storage_image_manifest.c.md`.

## The slots

The slots that `init` or `reload` made stay. The found types of the image take the slots after them, in the order of the image.
So a slot that a module keeps in its persistent memory names the same type in each world.
A type that only this world found goes out of the slots, and an ask that waits for a barrier goes too.
The count of the users of each type follows. The shape is equal, so each type that has no other holder is in the list of the image.

The apply lays the span region of each module out after it, so no slot is without its columns.
The workers of a split module share the arrays of the slots, so they get the new arrays at once.

## The checks

An image that ends before this part comes from a version of Bridge that did not write it, and is refused with that reason.
Each type must be a type of this world that the module may hold and holds in no other slot.
The first read makes the room for the slots, and never less than the module uses now.

## Functions

| Function | Result |
| --- | --- |
| `is_free` | Tells if a module may hold a type and does not hold it yet, before place `i` of the list. |
| `put_found` | Takes the found and the asked types out of the slots of a module, and gives it the found types of the image. |
| `make_room` | Makes the room for the slots. Gives false if there is no memory. |
| `read_found` | Reads the list of one module. |
| `storage_restore_found` | Reads the list of each module. |

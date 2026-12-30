# src/storage/storage_restore_found.c

This file reads the types that each module found or asked for, the last part of the manifest: `docs/intern/storage/storage_image_manifest.c.md`.

## The slots

The slots that `init` or `reload` made stay. The found types of the image take the slots after them, in the order of the image.
So a slot that a module keeps in its persistent memory names the same type in each world.
A type that only this world found goes out of the slots, and an ask of this world that waits for a barrier goes too.
The asked types of the image take the places after the slots. So the next barrier makes slots of them, as in the world of the image.

The count of the users of each type follows. The shape is equal, so each type that has no other holder is in the list of the image.

The apply lays the span region of each module out after it, so no slot is without its columns.
The workers of a split module share the lists of the slots, and get the new count at the next hand-out: `docs/intern/schedule/schedule_slices.c.md`.

## The checks

An image that ends before this part comes from a version of Bridge that did not write it, and is refused with that reason.
Each type must be a type of this world that the module may hold and holds in no other slot.

The types must have room in the spans of the module of this world, whose config can state less: `docs/intern/abi/abi_spans.c.md`.

The check of the types also keeps `put_found` inside of its lists, which do not grow: `docs/intern/abi/abi_find.c.md`, *The room of the slots*.
With it, no 2 slots of the module name 1 type. So the slots are never more than the types of the world.
A list that names a type 2 times could be longer than the room. The test build claims the room before the write.

The 2 counts of an image can be so large that their sum wraps in 32 bits. So the walk of the types counts in 64 bits.

## Functions

| Function | Result |
| --- | --- |
| `find_free` | Gives the type at place `i` of the list, or null if the module may not hold it, or holds it already before that place. |
| `drop_found` | Takes the found and the asked types out of a module. |
| `put_found` | Gives a module the found and the asked types of the image, in place of its own. |
| `read_found` | Reads the list of one module. |
| `storage_restore_found` | Reads the list of each module. |

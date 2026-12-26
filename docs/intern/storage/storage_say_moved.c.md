# src/storage/storage_say_moved.c

This file tells why a type of an image is not the type of the world: `docs/intern/storage/storage_restore_manifest.c.md`.

## The reasons

The caller found that the types differ, and sets the image back to the record of its first type.
A record has 6 numbers, the length of its name, then the name. The walk reads each record until one is not a type of the world.

A type of the world that the image does not have can stand before it. So the record where the caller stopped can be the same in both.
The two counts are equal, and a name comes once in a world.
So a walk to the end tells that the image has a name twice, or the same records in another order.
A name of the world has at most `NAME_MOST` bytes, and the text shows no more of a name of the image.

The first of these that is true gives the text:

1. The world has no type of this name.
2. The ids differ.
3. The sizes differ.
4. The storage or the fingerprint differs.
5. The slot differs.

## Functions

| Function | Result |
| --- | --- |
| `find_named` | Gives the type of the world of a name, or null. |
| `say_fields` | Puts into `line` which of the size, the fields and the slot differs. |
| `say_place` | Puts into `line` that the world has no such type, that its id differs, or the text of `say_fields`. |
| `say_type` | Reads one record. Refuses the image with the reason if it is not a type of the world. False if it is. |
| `storage_say_moved` | Refuses the image with the reason of the first record that differs. |

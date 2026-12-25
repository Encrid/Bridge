# src/storage/storage_say_moved.c

This file tells why a type of an image is not the type of the world: `docs/intern/storage/storage_restore_manifest.c.md`.

## The reasons

`type` is where the record of the type begins: its 6 numbers, the length of its name, then the name.
The caller read the whole record, so each byte of it is inside the image.
The first of these that is true gives the text:

1. The world has no type of this name.
2. The ids differ.
3. The sizes differ.
4. The storage, the slot or the fingerprint differs.

## Functions

| Function | Result |
| --- | --- |
| `find_named` | Gives the type of the world of a name, or null. |
| `say_places` | Puts into `line` which number of the record differs. |
| `storage_say_moved` | Puts into `line` the reason that names the type, and refuses the image. |

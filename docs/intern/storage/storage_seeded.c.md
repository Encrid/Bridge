# src/storage/storage_seeded.c

This file gives a declared type the id and the slot of its seed: `docs/intern/storage/storage_seed.c.md`.

## The seat

`storage_declare` calls it with the name of the type, after it found the first free id and slot.
If a seed has the name, and its id and its slot are free, the type takes them.
Else the type keeps the first free id and slot, and the apply refuses the image later with a reason that names the type.

## Functions

| Function | Result |
| --- | --- |
| `is_seat_free` | Tells if the id and the slot of a seed are free for a type. |
| `storage_seat_seed` | Gives a type the id and the slot of the seed with its name. |
| `storage_drop_seeds` | Frees the seed. |

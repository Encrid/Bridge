# src/storage/storage_restore_modules.c

This file reads the modules and their workers, the section 9 of an image: `docs/intern/storage/storage_image_modules.c.md`.

## The checks

The flags must hold no other bit, and bit 1 must be 0. `renewed` must equal the world.

The ids of a spawn block must fit its room, and each must be below `entities`.

The block of a worker must have `id_next` at 0. Only a phase takes from it, and the barrier of that phase fills it again.

The room comes from `spawns` of the config of this world, which the image does not hold. So an image with fewer ids is right, and one with more ids is refused.
`working` is not checked: `docs/intern/storage/storage_check_world.c.md`, *The facts that an image states*.
The queue of each module is read by `docs/intern/storage/storage_restore_queue.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `read_module` | Reads the values, the ids and the queue of one module. |
| `storage_restore_modules` | Reads the section 9. |

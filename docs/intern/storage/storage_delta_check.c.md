# src/storage/storage_delta_check.c

This file checks a delta against the world before and after the join: `docs/intern/storage/storage_delta.c.md`.

## Before the join

The pad after `since` must be zero.
The tick of the header is the tick of the sender at the take, and it must be after `since`.
An apply sets the tick of the world to that tick, so another delta of the same `since` then fails the next check.
So an older delta of the same tick is refused, and so is a delta of a sender at an older state.
The world must follow an apply, at the tick `since`, and its base must hash to `follows_sum`: `docs/intern/storage/storage_image_world.c.md`.
So the world did not change after the image that the delta follows.

## After the join

The sender states its checksum in the header. The hash of the sections of the join must equal it.
This check refuses each join that does not give the state of the sender:

- a delta of a world with other modules or another layout,
- a delta that leaves out a write outside the terms of a system, which has no stamp.

## Functions

| Function | Result |
| --- | --- |
| `storage_delta_follows` | Checks the pad, the tick of the header against `since`, the tick of the world, and the hash of the base. |
| `storage_delta_target` | Keeps the stated checksum in `delta_sum`, and checks the hash of the join against it. |

# src/bridge/bridge_apply.c

This file puts an image into the world for the host: `bridge_apply_image` and `bridge_seed_image`.
`docs/extern/bridge.h.md`, *bridge_apply_image*, tells what a host gets.

## After an apply

`storage_apply_any` writes the state and rebuilds what storage derives from it. The image may be a delta: `docs/intern/storage/storage_delta.c.md`.

A refusal before storage writes, `STORAGE_REFUSED`, changed nothing. So the apply stops there, and costs only the checks.

Else this file rebuilds what the world derives from the state.
It puts each module that has work on the work list again, and builds the schedule for the new order of the systems.
Then it publishes all of the shared memory again, as a phase does after a load.
It does so after `STORAGE_WROTE_BACK` too, since the pass that writes may have changed the shared memory before the copy came back.
After an apply that succeeds, `storage_follow` notes it, so the next delta can follow it.

## Functions

| Function | Result |
| --- | --- |
| `note_work` | Puts a module on the work list if its image had work. |
| `rebuild_work` | Builds the work list again from the modules and their workers. |
| `apply_now` | Applies the image, and says the reason of a refusal. After a write, it publishes the world again. |
| `bridge_apply_image` | Claims the world and calls `apply_now`. It gives -1 for a null `at`, a failed claim or a stopped world. |
| `bridge_seed_image` | Claims the world and calls `storage_seed_image` if no module is loaded. -1 as for `bridge_apply_image`. |

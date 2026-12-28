# src/bridge/bridge_apply.c

This file puts an image into the world for the host: `bridge_apply_image` and `bridge_seed_image`.
`docs/extern/bridge.h.md`, *bridge_apply_image*, tells what a host gets.

## After an apply

`storage_apply_any` writes the state and rebuilds what storage derives from it. The image may be a delta: `docs/intern/storage/storage_delta.c.md`.

Then this file rebuilds what the world derives from the state.
It puts each module that has work on the work list again, and lays the jobs of the systems in their new order.
The image tells which modules have work. `work_told` asks the next barrier to visit all of them: `docs/intern/block/block_apply.c.md`, *The first apply after an image*.
Each system keeps its level, since an image holds neither `[order]` nor `before`.

Then it publishes all of the shared memory again, as a phase does after a load.
`storage_end_publish` counts the rows on of each toggle, since an image holds the bits and not the counts: `docs/intern/storage/storage_toggle.c.md`.
Both happen after a refusal too, since the pass that writes may have changed the shared memory before the copy came back.
After an apply that succeeds, `storage_follow` notes it, so the next delta can follow it.

## Functions

| Function | Result |
| --- | --- |
| `note_work` | Puts a module on the work list if its image had work. |
| `rebuild_work` | Builds the work list again from the modules and their workers. |
| `apply_now` | Applies the image, says the reason of a refusal, and publishes the world again. |
| `bridge_apply_image` | Claims the world and calls `apply_now`. It gives -1 for a null `at`, a failed claim or a stopped world. |
| `bridge_seed_image` | Claims the world and calls `storage_seed_image` if no module is loaded. -1 as for `bridge_apply_image`. |

# src/bridge/bridge_spawn.c

This file takes ids for the host as a module: `bridge_spawn`.
`docs/extern/bridge.h.md`, *Writing the world*, tells what a host gets.

## As a module

`bridge_find_writer` turns an identity into its module, and refuses a module that is not loaded or that stopped.
It clears the refusal of the module, so a refusal of this call does not stay for its next call.
Then `spawn_now` calls the entry of the module, `abi_spawn`, for each id.
So the host uses the reserve of ids of the module, with the same checks.
A module that a host names never has a lender: a reload discards the old instance, which alone borrows, before it returns.
`bridge_alloc` finds its module the same way: `docs/intern/bridge/bridge_alloc.c.md`.

## The refill

A module spawns between two barriers at most its `spawns`, and a barrier refills the reserve.
The host spawns between two phases, where no system runs. So `refill_short` refills the reserve at once when it holds too few ids.
It does what the barrier does for those ids: storage ends the hold on the ids spawned so far, and `block_refill` tops the reserve up.

`spawn_now` first asks `get_reach` how many ids a full reserve would hold, and refuses a `count` above it.
So a refused call hands out no id and takes none from storage: the image and the checksum stay the same. `abi_spawn` cannot refuse one of the ids.
A host thus spawns any number of ids over several calls, `spawns` at most in one call.

A barrier hands out the ids of the modules that did work: `docs/intern/block/block_work.c.md`.
A spawn of the host calls nothing of the module, so `refill_short` notes the work, also when it has nothing to refill.
Else another module could not destroy the entity until the first one did something.

## Functions

| Function | Result |
| --- | --- |
| `bridge_find_writer` | The running module of an identity, or null with a record. |
| `get_reach` | Gives how many ids the module could give now: what it holds if that is `count` or more, else what a refill would give. |
| `refill_short` | Notes the work of a spawn. Hands out the spawned ids and refills the reserve of the module, when it holds fewer than `count`. Marks the log of the ids, so a delta of this tick holds the whole block: `docs/intern/storage/storage_id_log.c.md`. |
| `spawn_now` | Takes `count` ids, or none with a record. |
| `bridge_spawn` | Claims the world and calls `spawn_now`. 1 when it cannot claim it. |

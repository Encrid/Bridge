# src/storage/storage_ref_close.c

This file finds each holder that the cascades of a barrier reach, before any field becomes 0.

## Why before

An observer of `BRIDGE_ON_LEAVE` gets the value that the entity had at the start of the barrier: `docs/extern/bridge_abi.h.md`, *Removed values*.
A holder can name a dead entity in a field of clear, and go by a cascade in a later round.
So a doomed holder must keep its fields until the round that destroys it.

## The walk

`storage_close_doom` takes each entity that the fold destroyed, and dooms the holders whose field of cascade names it.
Then it goes over the list of the doomed, which grows on the way, and does the same for each.
A doomed holder that keeps a component becomes a husk. Its id stays good, so nothing that names it goes.
The walk ends, since `doom_holder` puts each holder in the list once.

## Functions

| Function | Result |
| --- | --- |
| `storage_forget_held` | Takes the entries that each changed entity holds, except those of a holder whose fields name the same entities. |
| `is_cascade` | True when a field of cascade of the holder names the target of the entry. |
| `doom_holders` | Dooms each living holder that names the entity in a field of cascade. |
| `leaves_husk` | True when the entity carries a component that a destroy keeps. |
| `storage_close_doom` | Dooms each holder that the cascades reach. |

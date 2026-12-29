# src/storage/storage_ref_close.c

This file finds each holder that the cascades of a barrier, an unload or a release reach, before any field becomes 0.

## Why before

An observer of `BRIDGE_ON_LEAVE` gets the value that the entity had at the start of the barrier: `docs/extern/bridge_abi.h.md`, *Removed values*.
A holder can name a dead entity in a field of clear, and go by a cascade in a later round.
So a doomed holder must keep its fields until the round that destroys it.

## The walk

`storage_close_doom` takes each entity that the fold destroyed, and dooms the holders whose field of cascade names it.
With `left`, it dooms each holder that stayed at an earlier barrier: `docs/intern/storage/storage_ref_again.c.md`.
Then it goes over the list of the doomed, which grows on the way, and does the same for each.
A doomed holder that keeps a component becomes a husk. Its id stays good, so nothing that names it goes.
The walk ends, since `doom_holder` puts each holder in the list once.

A strip, a sweep and a release destroy entities with no fold, so the list of the changed has none of them.
`storage_mend_refs` then dooms the first holders: `docs/intern/storage/storage_ref_mend.c.md`.
A delete destroys the carriers of its type in a fold, as a barrier does.

## A dead holder

`storage_doom_holders` does not test if the holder of an entry lives, since no entry in the lists has a dead one:

- `storage_forget_held` runs first, and takes each entry of an entity that the fold destroyed: `storage_refs_same` is false for a dead entity.
- An entity goes with no fold only at an unload and at a release of ids. `storage_mend_refs` then frees its entries: `docs/intern/storage/storage_ref_mend.c.md`.
- A load or a reload that fails gives back ids with no fold too: `docs/intern/storage/storage_ids_back.c.md`. No barrier placed them, so they hold no entry.
- An image with an entry of a dead holder is refused. `walk_entity` counts 0 fields for a dead entity, so its list has no entry: `docs/intern/storage/storage_check_refs.c.md`. The fact `spoil_holder` of `tests/rules/rules_spoiled_facts.c` shows it.

The test build claims it at each entry that `storage_doom_holders` and `storage_settle_target` read.

## An entry with another type

An image can give an entry a type that its holder does not carry, and Bridge takes it. A barrier that destroys its target dooms nothing and clears nothing for that entry, and frees it.
The type of a singleton is the exception: its field becomes 0 if it names the same target, as its own entry would do.

## Functions

| Function | Result |
| --- | --- |
| `storage_forget_held` | Takes the entries that each changed entity holds, except those of a holder whose fields name the same entities. |
| `is_cascade` | True when a field of cascade of the holder names the target of the entry. |
| `storage_doom_holders` | Dooms each holder that names the entity in a field of cascade. |
| `leaves_husk` | True when the entity carries a component that a destroy keeps. |
| `storage_close_doom` | Dooms each holder that the cascades reach, and with `left` those of an earlier barrier. |

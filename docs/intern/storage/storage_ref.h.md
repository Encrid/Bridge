# src/storage/storage_ref.h

This header gives the small steps that the index of references shares.

## A place of a reference

`storage_set_refs` gives each type that holds references a list, `ref_at`: an item for each such field, however deep.
An item is the offset of the field in the value, shifted left by one. Its low bit is `REF_CASCADE` for a field of cascade.
`ref_types` is the set of the types that have such a list. A sum over a set of types thus walks only those bits.

## The doom

A holder whose field of cascade names a dead entity goes into `doomed`, once: `doom_bits` keeps it out of the list a second time.
A husk is not doomed, since a destroy of a husk is nothing. Its kept component can name the dead entity for good, so a doom would come back at each round.
`storage_doom` then destroys the doomed holders, after the steps of the barrier: `docs/intern/storage/storage_refs.c.md`.

It declares `storage_refs_same`: `docs/intern/storage/storage_ref_same.c.md`.
It also declares `storage_settle_single`: `docs/intern/storage/storage_ref_mend.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `count_refs` | The sum, over the types of a set, of their fields that clear or cascade. |
| `ref_field` | The field at an item of `ref_at`, in the value at `to` of the shared memory. |
| `get_holder_id` | The id of a holder at its current generation. 0 for the entity of the singletons. |
| `doom_holder` | Adds a holder to the list of the doomed, once, if it is no husk. |
| `clear_named` | Writes 0 into each field of clear of a holder that names the target, and dooms the holder when a field of cascade names it. Marks the column when a field changed. |

# src/storage/storage_ref_again.c

This file dooms again each holder that stayed at an earlier barrier.

## The list

A doomed holder that keeps a component stays while its husk has no room: `docs/intern/storage/storage_ref_left.c.md`.
It still names the dead entity, but the index has no entry for that name. So no walk of the index finds it.
`storage_clear_left` sets its bit in `left_bits`, and `left`. Both are in the world only, and no image states them.

A barrier with no such holder tests `left` and nothing else.
With one, `storage_doom_left` takes each bit that is set, and dooms the holder if a field of cascade still names a dead entity.
A holder that went, lost the component or got another name has no such field, so its bit just goes.
If a doomed one finds no room again, the round sets its bit again.

The barrier reads 1 word for each 64 indices of the world, and the values of the holders with a bit.

## The order

The walk takes the holders by index, not in the order in which they stayed.
So the holder that gets the first free table depends only on the state of the world.

## After an image

An image or a delta can have such holders, and does not tell which ones.
So `storage_seek_left` sets every bit, and the next barrier looks at each entity once.
That dooms the same holders as in the world of the image. Each entity that names a dead one there has its bit, or is a husk, which nothing dooms.

## Functions

| Function | Result |
| --- | --- |
| `has_dead` | True when a field of cascade of a type names a dead entity, in the value that a holder has of the type. |
| `names_dead` | True when a live entity has such a field. False for the index 0 and for an index that no entity had. |
| `doom_word` | Takes the 64 bits of a word, and dooms each holder that still names a dead entity. |
| `storage_doom_left` | Takes each word of `left_bits`, if `left` is set. |
| `storage_seek_left` | Sets each bit and `left`, if the world has an index of references. |

# src/storage/storage_ref_again.c

This file dooms the holders again that a barrier left for want of room.

## The list

A doomed holder that keeps a component stays while its husk has no room: `docs/intern/storage/storage_ref_left.c.md`.
It still names the dead entity, but the index has no entry for that name. So no walk of the index finds it.
`storage_clear_left` sets its bit in `left_bits`, and `left`. Both are in the world only, and no image states them.

A barrier with no such holder tests `left` and nothing else.
With one, `storage_doom_left` takes each bit that is set, and settles the holder as a changed one: `storage_settle_holder`.
That dooms the holder if a field of cascade still names a dead entity.
A holder that went, lost the component or got another name has no such field, so its bit just goes.
If a doomed one finds no room again, the round sets its bit again.

The barrier reads 1 word for each 64 indices of the world, and the values of the holders with a bit.

## A name that comes to life

A field can name an id that Bridge did not give yet. Its holder is doomed as for a dead entity, and can stay too.
A spawn can give that id later. The settle then adds the entry that the name has at each other holder. The holder stays while that entity lives.

Without it, the end of that entity would not find the holder. A world that takes an image looks at each holder, so it would find it.

## The order

`storage_close_doom` calls `storage_doom_left` before a field of clear becomes 0: `docs/intern/storage/storage_ref_close.c.md`, *Why before*.
Only the settle of the barrier itself does so. Else each round would doom the holders that the round before left, and the rounds would not end.
The walk is after the doom of what the changed entities name. That order comes from the fold, and is the same in a world that took an image.

The walk takes the holders by index, not in the order in which they stayed.
So the holder that gets the first free table depends only on the state of the world.

## After an image

An image or a delta can have such holders, and does not tell which ones.
So `storage_seek_left` sets every bit, and the next barrier settles each entity once.
Each other entity has all its entries, so the settle changes nothing for it.
A husk is left out. Nothing dooms it, and it has no bit in the world of the image, so an entry for it would make the 2 differ.

## Functions

| Function | Result |
| --- | --- |
| `doom_word` | Takes the 64 bits of a word, and settles each holder that lives and is no husk. |
| `storage_doom_left` | Takes each word of `left_bits`, if `left` is set. |
| `storage_seek_left` | Sets each bit and `left`, if the world has an index of references. |

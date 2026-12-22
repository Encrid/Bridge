# src/storage/storage_ref_index.c

This file keeps the index of references: who names whom, in a field of clear or cascade.

## An entry

An entry, `storage_ref_t`, has 32 bytes: the full id of the target, the index of the holder, the type of the holder, and three links.
The pool has an entry for each field that `[budget] references` counts, and one more, since entry 0 means none.
A holder that names a target twice, in one type, has one entry: the holders of a target come once each.

## Two lists

`by_target` heads, for each index, a list of the entries that name it. The list is a ring, kept in the order the entries came.
The head keeps the tail in its `t_prev`, so an entry joins at the end in a step. Thus `holders` gives the same order on each run.

`by_holder` heads, for each index, a list of the entries that the entity holds. It needs no order, so it has one link.
A freed entry goes to the head of `ref_free`, and its type becomes `REF_FREE`, so a walk of the pool skips it.

## The stamps

Only this file changes an entry or a head after a load. Each change stamps the entries that it writes, before the write.
It also stamps the page of the heads of the target or of the holder whose list it changes: `docs/intern/storage/storage_page.h.md`.
An apply writes the whole pool, and then gives each stamp the tick before the image.

## Functions

| Function | Result |
| --- | --- |
| `take_entry` | An entry from the free list, or the next entry never used. |
| `link_target` | Puts an entry at the end of the list of its target. |
| `unlink_target` | Takes an entry out of the list of its target. |
| `storage_add_ref` | Adds the entry of a holder, a type and a target, unless the holder has it already. |
| `storage_forget_ref` | Takes an entry out of both lists, and frees it. |

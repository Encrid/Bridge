# src/storage/storage_merge_refs.c

This file joins the section 7, the references: `docs/intern/storage/storage_image_ref_parts.c.md` tells the form in a delta.

## The entries

A whole section, with 0 as its fourth number, is copied. Else the fourth number must be 1. Else the join refuses.
Parts are also refused in a world with no pool of references. A pool has its entry 0 always, so the base then holds a `ref_high` of 1 or more.
The output takes the counts of the delta, with 0 as the fourth number.

The entries from 1 to the `ref_high` of the delta come in order. An entry in a run comes from the delta.
Each other entry comes from the base, which must hold it.
So the join copies each gap between runs from the base at once, and a gap past the pool of the base is a refusal.
A run out of its order, or past `ref_high`, is a refusal too.

## The heads

The heads cover the `high` of the index of the delta, which the join of the section 3 keeps in `top`.
The join writes `by_target` in one pass over the pages, then `by_holder` in a second pass.

A page of the delta wins. Else the heads come from the base, up to the `high` of the base, which the join keeps in `had`.
The heads past `had` are 0: an entity that the base does not hold was made after `since`.
Each entry that such an entity holds or names stamps its page, so a page with no stamp holds no entry.
A page of the delta that no pass took is a refusal.

## Functions

| Function | Result |
| --- | --- |
| `put_base` | Copies a number of bytes from the base, and puts 0 bytes after them up to a second number. |
| `put_slots` | Puts each entry: the runs of the delta and the gaps from the base. |
| `put_head_page` | Puts one page of one list of heads, from the delta, or from the base and 0 past it. |
| `put_heads` | Puts `by_target` and `by_holder` by pages. Refuses a page of the delta that no pass took. |
| `storage_merge_refs` | Joins the section 7. |

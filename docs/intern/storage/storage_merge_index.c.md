# src/storage/storage_merge_index.c

This file joins the section 3, the entity index: `docs/intern/storage/storage_image_pages.c.md` tells the form in a delta.

## The pages

The delta gives `high`, `free_head`, the count of its pages and `whole`. `high` must fit `[budget] entities`. `top` keeps it.
Its count of pages must fit the pages up to `high`. `whole` must be 0, or 1 with no page, and else the join refuses.

When `whole` is 1, the join copies the index of the delta.
The output holds the entries, the spare bits and the husk bits up to `high`, as a full image does.

The join writes each part in its own pass over the pages, in page order.
A page that the delta holds comes from the delta. Its pages come in rising order, so one cursor walks them.
Any other page comes from the base, and the base must hold all of it.
So a page past the `high` of the base that the delta leaves out is a refusal.

After the passes, each page of the delta must be joined. A page out of its order, or past `high`, stays out, and that is a refusal.
The last page of a delta holds only the entries up to `high`, so its length follows from `high`.
The join checks that a whole page fits in the section at its head, so no later read of the page passes the end.

## Functions

| Function | Result |
| --- | --- |
| `part_at` | Where part `part` of a page of `n` entries starts: the entries, the spare bits or the husk bits. Part 3 gives the length of the page. |
| `base_at` | Where part `part` of the entries from `first` starts in the base. |
| `put_page` | Puts one part of one page, from the delta or from the base. |
| `put_parts` | Copies a whole index, or puts each part of each page, with the pad after the entries. Checks that each page of the delta was joined. |
| `storage_merge_index` | Joins the section 3. |

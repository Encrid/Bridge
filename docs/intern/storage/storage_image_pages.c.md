# src/storage/storage_image_pages.c

This file writes the section 3 of a delta: the pages of the entity index that changed: `docs/intern/storage/storage_image.h.md`, *A delta*.

## The pages

A page holds 64 entries of the index, so its spare bits and husk bits are one word each. `page_stamps` holds the tick of its last change: `docs/intern/storage/storage_page.h.md`.
The section holds `high`, `free_head`, the count of the pages that it holds, and `whole`.
Then each page with a stamp at or after `since` comes in page order.
A write of an entry gives its page the tick of the world, so only the pages written since `since` come.
After the 16 bytes of its head, the section has nothing of the index outside those pages.

A page costs 8 bytes more than its entries in the whole form. When the pages are not smaller than the whole index, `whole` is 1 and the count 0.
The index then follows as in a full image.

A page puts its number and a zero, then its entries up to `high`, padded to 8 bytes.
Then it puts its spare bits and its husk bits, masked at `high`.
Without `page_stamps`, each page comes.

`storage_column_len` gives the length of one column of a table in an image, the toggle bits included.
The join of a delta reads the columns with it: `docs/intern/storage/storage_merge_rows.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `is_page_since` | Whether a page changed at or after `since`. |
| `is_index_parted` | Whether the changed pages are smaller than the whole index. Counts them. |
| `put_page` | Puts one page. |
| `storage_delta_index` | Puts the head of the section 3 of a delta, and its pages. True when it put pages; else the caller puts the whole index. |
| `storage_column_len` | Gives the length of a column of type `id` with `rows` rows, or `UINT64_MAX` for an id that names no type. |

# src/storage/storage_image_pages.c

This file writes the section 3 of a delta: the pages of the entity index that changed: `docs/intern/storage/storage_image.h.md`, *A delta*.

## The pages

A page holds 1024 entries of the index. `page_stamps` holds the tick of its last change: `docs/intern/storage/storage_page.h.md`.
The section holds `high`, `free_head`, the count of the pages that it holds, and a zero.
Then each page with a stamp at or after `since` comes in page order.

A page puts its number and a zero, then its entries up to `high`, padded to 8 bytes.
Then it puts its spare bits and its husk bits, masked at `high`.
Without `page_stamps`, each page comes.

`storage_column_len` gives the length of one column of a table in an image, the toggle bits included.
The join of a delta reads the columns with it: `docs/intern/storage/storage_merge_rows.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `is_page_since` | Whether a page changed at or after `since`. |
| `put_page` | Puts one page. |
| `storage_delta_index` | Puts the section 3 of a delta. |
| `storage_column_len` | Gives the length of a column of type `id` with `rows` rows, or `UINT64_MAX` for an id that names no type. |

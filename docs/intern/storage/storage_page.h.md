# src/storage/storage_page.h

This file compares ticks, and stamps the pages of the entity index for a delta: `docs/intern/storage/storage_image_pages.c.md`.

## The pages

`page_stamps` holds a tick for each page of `STAMP_PAGE` entries of the index. It is null while `track_changes` is off, and `stamp_page` then does nothing.
Each write of an entry, a spare bit or a husk bit stamps its page.
A tick comes after another by the rule of `is_since`, so the compare works across the wrap of 32 bits.

## Functions

| Function | Result |
| --- | --- |
| `is_since` | Whether a stamp is not before a tick: their difference, as a signed 32-bit number, is 0 or more. |
| `stamp_page` | Gives the page of the entry at `index` the tick of the world. |

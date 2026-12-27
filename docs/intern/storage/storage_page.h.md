# src/storage/storage_page.h

This file stamps the pages of the entity index and the slots of the cells for a delta: `docs/intern/storage/storage_image_pages.c.md`.

## The pages

`page_stamps` holds a tick for each page of `STAMP_PAGE` entries of the index. It is null while `track_changes` is off, and `stamp_page` then does nothing.
Each write of an entry or of a husk bit stamps its page. A spare bit changes only together with the entry of its index.
A tick comes after another by the rule of `is_since`: `docs/intern/storage/storage_since.h.md`.

`cell_stamps` holds a tick for each slot of the section 6, by `2 * id + kind`: `docs/intern/storage/storage_cell_marks.h.md`.
Each write of a direct-indexed cell, a given bit or a list cell stamps its slot. It is null while `track_changes` is off.

`ref_stamps` holds a tick for each entry of the pool of references, and `head_stamps` one for each page of `by_target` and `by_holder`.
Each write of an entry stamps it, with the page of the entity whose list it changes: `docs/intern/storage/storage_ref_index.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `stamp_page` | Gives the page of the entry at `index` the tick of the world. |
| `stamp_ref` | Gives the entry `slot` of the pool, and the page of `entity` in the heads, the tick of the world. |
| `stamp_cells` | Gives the slot of kind `kind` of the type `id` the tick of the world. |

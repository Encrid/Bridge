# src/storage/storage_image_cells.c

This file writes the cells that no table holds, the section 6 of an image: `docs/intern/storage/storage_image.h.md`.
The types come in id order. Each puts the place of its cells and of its list record, then the parts of its layout.
A declare takes both blocks from the column region, so their places depend on history.
The image holds the gaps of that region, so an apply puts both blocks where the image says.

In a delta, a head states whether the slots go as parts. Then the direct-indexed cells and the list cells of a type each go as a part or whole: `docs/intern/storage/storage_image_cell_part.c.md`.

| Layout | Parts |
| --- | --- |
| Direct-indexed | The bits of the given cells up to `high`, then the cells up to `high`. |
| Singleton | Whether it is set, then its value when it is. |
| A type with lists | The cell of each list of each holder: one holder for a singleton, else each entity up to `high`. |

A sparse set keeps its rows in the table of its set, so the sections 4 and 5 hold it.

## Functions

| Function | Result |
| --- | --- |
| `put_padded` | Puts bytes, padded to 8. |
| `put_direct` | Puts the given bits and the cells of a direct-indexed type. |
| `put_lists` | Puts the cells of the lists of a type. |
| `put_type` | Puts the parts of one type. |
| `storage_image_cells` | Puts the section 6. |

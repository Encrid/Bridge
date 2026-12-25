# src/storage/storage_image_cell_part.c

This file writes one slot of the section 6 in a delta: `docs/intern/storage/storage_image_cells.c.md`.

## The form

In a delta, the section 6 starts with `parted` and a zero, as 2 numbers of 32 bits.
`parted` is 0 when the marks are new, or when the layout of the types changed at or after `since`. The rest of the section is then whole, as in a full image.
Else `parted` is 1, and each slot starts with `part` and `runs`. A slot is the cells of a direct-indexed type, or the list cells of a type.

A part holds only the holders whose tick is at or after `since`, in runs. Then `part` is 1.
Each run states its first holder and its count. Then come the given bits, a byte for each holder, and then the values.
Each of the two is padded to 8, as in a run of a toggle in the section 5.
A list cell has no bits.

`part` is always 1 when `parted` is 1. The take refreshes each mark first, so a slot has its mark, with the holders of now.
A mark that was born at or after `since` comes with a change of the layout, so `parted` is then 0. A full image holds no `parted`, no `part` and no `runs`.

## Functions

| Function | Result |
| --- | --- |
| `put_run` | Puts one run from the copy of the mark. |
| `storage_image_parted` | Whether a delta holds the slots of its section 6 as parts. |
| `storage_image_cell_part` | Puts the head of a slot in a delta, and its runs for a part. True when it put a part. |

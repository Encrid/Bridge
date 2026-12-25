# src/storage/storage_merge_bits.c

This file joins the bits of a toggle: the runs of the delta and the bits of the base: `docs/intern/storage/storage_merge_part.c.md`.

## The join

It reads the runs from a copy of the stream of the delta, so `storage_merge_bytes` then reads them again for the values.
A row of a run takes the low bit of its byte. Another row takes its bit from the base, or 0 past the rows of the base.
It puts the bits in words of 64, up to `rows`, as an image puts them. A bad run gives no refusal here: `storage_merge_bytes` refuses it.

## Functions

| Function | Result |
| --- | --- |
| `read_bit_run` | Reads the next run of the copy: its rows and its bytes. |
| `get_bit` | Gives the bit of row `i`. |
| `storage_merge_bits` | Puts the bits of the column for each row. |

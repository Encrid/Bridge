# src/storage/storage_list_put.c

This file places the items of lists: at an attach, a write of the host, a setting and a clone.

## The queued form

A queued value carries the items of each list after it. There, `at` of a head counts from the start of the value.
With `at` at 0, the items are already in the row, since `attach` refused a `count` past the room there.
A list that fits its room goes in the row. A longer one takes a block of exactly `count` items.
With no block, the list is written empty, and the count of failures rises: `[budget] heap`.

A block has a size that is a multiple of `HEAP_STEP`, and `storage_clear_rest` writes 0 after its last item.
An image holds whole blocks, and nothing of a gap of the heap. So a peer that took an image can have other bytes in a gap.
Without the zeros, a list there would give another checksum than in the world of the image.

## Functions

| Function | Result |
| --- | --- |
| `storage_clear_rest` | Writes 0 in a block after its first `used` bytes, up to the end of a block taken for `len` bytes. |
| `storage_place_items` | Places `count` items from `from` into the row or a new block, and writes the head. 1 when no block was found. |
| `storage_put_lists` | Places each list of a queued value. It gives the failures. |
| `storage_put_value` | Marks the blocks of the old value, copies the new one, and places its lists. It gives the failures. |
| `storage_copy_lists` | Copies each block of the source of a clone into a block of the copy. It gives the failures. |

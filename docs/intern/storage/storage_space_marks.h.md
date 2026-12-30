# src/storage/storage_space_marks.h

This file states the marks of the section 8, the heap and the shares of the modules.

## The heap

`heap_mark` holds a copy of the list of blocks of the heap at the last refresh, with 2 ticks for each block.
`ticks` is the last tick at which the head or the bytes of the block changed. `gaps` is the last tick at which a block between it and the block before it went away.
`tail` is that tick for the blocks after the last block.

`edits` is the count of edits of the heap at the last refresh, and `born` the tick of the first refresh.
`heap_copy` of storage holds a copy of the bytes of each block, at the place of the block in the heap. So a block that keeps its place keeps its copy.

## The shares

`share_mark` holds a copy of the bytes in use of each range of the arena, at its place. It holds a tick for each chunk of `SHARE_CHUNK` bytes.
`sum` is a sum of the layout of the shares: the counts and places of each module and each of its ranges. `born` is the last tick at which it changed.

## Functions

| Function | Result |
| --- | --- |
| `is_same_block` | Whether two blocks have the same place, length, owner and type. |
| `holds_blocks` | Whether a mark and the heap have equal blocks, for the claim of a test build. |
| `share_use` | Gives the bytes in use of the range `i` of a share, from its head and the place and length of the range. |
| `module_use` | Gives the bytes in use of the range `i` of a module. |

It also declares `storage_mark_heap`, `storage_mark_shares` and `storage_drop_space_marks`.

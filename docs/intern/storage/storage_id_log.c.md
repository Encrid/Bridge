# src/storage/storage_id_log.c

This file keeps the log of the ids of a module, so that a delta can send only the tail of its spawn block.

## The window

A refill moves the unused ids to the front, and storage fills the rest of the block: `docs/intern/block/block_module.c.md`.
So the block is a window on the stream of ids of the module, and the stream only grows at the back.
The ids added at or after `since` are thus a tail of the block. The rest of the block is the back of the block at `since`.

## The log

`ids_log` holds the count of ids added since the load, and a ring of the last 16 refills that added ids.
Each entry holds the tick of the refill and the count before it.
`tick` is the tick of the last change that is not a window: a refill that gives ids back, or a restore.

## The tail

`storage_ids_tail` walks the ring from the newest entry while its tick is at or after `since`.
The tail is the count now less the count before the oldest such entry, at most `id_count`.
The whole block goes when `tick` is at or after `since`, or when the ring lost an entry that may be in the tail.

## Functions

| Function | Result |
| --- | --- |
| `storage_note_ids` | Logs a refill that added ids, with its tick. |
| `storage_ids_tail` | Gives the count of ids at the back of the block that a delta of `since` must hold. |

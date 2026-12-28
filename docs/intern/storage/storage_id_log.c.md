# src/storage/storage_id_log.c

This file keeps the log of the ids of a module, so that a delta can send only the tail of its spawn block.

## The window

A refill moves the unused ids to the front, and storage fills the rest of the block: `docs/intern/block/block_module.c.md`.
So the block is a window on the stream of ids of the module, and the stream only grows at the back.
The ids added at or after `since` are thus a tail of the block. The rest of the block is the back of the block at `since`.

## The log

`ids_log` holds the count of ids added since the load, the last restore, or the clone of a worker.
It also holds a ring of the last 16 refills that added ids. Each entry holds the tick of the refill and the count before it.

`count` of the ring has 64 bits. A count that comes back to 0 would hide the older entries, and the tail would be too short.
No claim reaches 2^32 refills, and no setting of the test build moves this count.
`tick` is the tick of the last change that a delta cannot send as a tail.
These changes are a refill that returns ids, and a restore.

## A refill outside a barrier

A barrier advances the tick, so the ids of a refill at a barrier come after each image of an earlier tick.
A refill outside a barrier does not advance it.
Such refills are a spawn of the host that finds too few ids (`refill_short`), and the first refill of a load (`start_loaded`).
An image taken at that same tick can then hold the new ids, and a delta of that tick counts them in the tail again.

A peer takes only a delta of a later tick than `since`, so a barrier ran between them. That barrier filled the block again.
The spawn that asked for the first refill took each id that the block had before it. So the 2 refills added at least as many ids as the block holds, also when few ids are free.
The tail is then the whole block, and the delta is right.
No image of the tick of a load holds the module, as the load ends with a barrier.

## The tail

`storage_ids_tail` walks the ring from the newest entry while its tick is at or after `since`.
The tail is the count now less the count before the oldest such entry, at most `id_count`.
The whole block goes when `tick` is at or after `since`.
It also goes whole when each of the 16 entries of the ring is, as the ring can then lack an older one.
A worker starts with an empty log: `reset_runs` clears the log that `module_clone_worker` copies from the main.

## Functions

| Function | Result |
| --- | --- |
| `storage_note_ids` | Logs a refill that added ids, with its tick. |
| `storage_ids_tail` | Gives the count of ids at the back of the block that a delta of `since` must hold. |

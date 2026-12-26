# src/storage/storage_usage.c

This file reports how many entities, tables and references a world holds now, and the most it has held, for `bridge_usage`.
It also tells the publish whether the columns of a table moved.

## What it counts

The entity index grows to `high` and never shrinks: a freed slot goes on a list and comes back before `high` rises.
So the live entities are `high`, less the one slot that is no entity, less the slots on the free list.
An apply takes the `high` of an image, which can be lower. `high_most` and `table_most` hold the most of before, so the peak is the larger of the two.
A husk is on no free list until it goes, so it counts among the live entities.
Tables and references keep a live count and a watermark of their own, so this file reads them without a walk.

## Functions

| Function | Result |
| --- | --- |
| `free_entities` | Walks the free list of the index and counts the slots on it, and the free bits of the ranges. |
| `storage_most_ids` | Gives the most entities that the world held at one time. |
| `storage_most_tables` | Gives the most tables that the world held at one time. |
| `storage_usage` | Gives a world's entities, tables and references, each as a live count and a peak. |
| `storage_is_reshaped` | Gives whether a touched table has `reshaped` set: its columns moved since the last publish. |

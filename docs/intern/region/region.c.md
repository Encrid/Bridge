# src/region/region.c

This file keeps the list of gaps of a region, and gives a piece back to the region.
`docs/intern/region/region.h.md`, *The gaps*, tells what a gap is.

## The room of the list

Each gap ends where a range begins, as a gap at the top is no gap. So `ranges` ranges have at most `ranges` gaps.
A range that gives back its end makes one more gap, for the time until that gap joins the next one.
So a list of gaps for `ranges` ranges has room for `ranges + 1` gaps, and only `region_make_room` adds that 1.

The caller makes this room before it holds the ranges, so a later give never asks for memory.
It hands over the most ranges that the region can then hold:

| Region | When | Ranges |
| --- | --- | --- |
| The columns | The create of the world | Each block that the budget allows: `docs/intern/block/block_create.c.md`, *The lists of gaps*. |
| The heap | The create of the world | Each block of `HEAP_STEP` bytes: `docs/intern/region/heap.c.md`, *The room*. |
| The persistent arena | A load, or a reload that takes a range | The ranges that the modules hold, and the new one. |
| The persistent arena | An image | The ranges that the image brings: `docs/intern/storage/storage_restore_space.c.md`, *The ranges of the arena*. |

So the list always has room for a freed piece. `add_gap` claims it, and guards against a full list writing past the room.
A piece that a full list keeps out is lost for the rest of the world.

## A piece given back

1. Find the place of the piece in offset order.
2. If a gap ends where the piece begins, add the piece to that gap.
3. If not, put a new gap for the piece at its place.
4. If the gap now ends where the next gap begins, join the two gaps.
5. If the gap now ends at `used`, set `used` to the start of the gap and take the gap out.

A gap at the top is not a gap: it becomes part of the space that was never used.

## Functions

| Function | Result |
| --- | --- |
| `region_make_room` | Makes room in the list for the gaps that `ranges` ranges can leave. False if there is not the memory, or if `ranges` is `UINT32_MAX`, whose room does not fit 32 bits. |
| `region_drop_gap` | Takes gap `i` out of the list and moves the gaps after it down. |
| `add_gap` | Records a freed piece in the gap before `i`, or in a new gap at `i`. Gives the index of its gap, or the count if the list is full. |
| `region_give` | Gives a piece back to the region, with the steps of *A piece given back*. A full list of gaps keeps the piece out. |
| `region_bump` | Adds `by` to `used` and lifts `peak` if `used` reaches a new high. |

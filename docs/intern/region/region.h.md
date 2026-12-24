# src/region/region.h

This header gives a region: a stretch of the shared block that the library hands out in pieces and takes back.
The column region and the persistent arena are regions.

## The gaps

The list of the free ranges is outside the block, where a stray write of a module cannot reach it.
A free range is a gap, kept by its offset from the start of the region.
The gaps are in offset order, and a gap is joined to the gaps that it touches.
A request takes the smallest gap that holds it before it takes fresh space.
A region never takes memory from outside itself: it refuses a request that it cannot meet.

## Types

| Type | Content |
| --- | --- |
| `range_t` | A range of a region: `at`, its offset from the start of the region, and `len`, its length in bytes. |
| `region_t` | A region: `gaps` and `count` of them, `room` gaps that the list has memory for, `used`, `peak` and `len`. |

Everything past `used` was never handed out. `peak` is the highest that `used` ever reached. `len` is the length of the region.

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `region_make_room` | `src/region/region.c` | Makes room in the list of gaps: `docs/intern/region/region.c.md`, *Functions*. |
| `region_drop_gap` | `src/region/region.c` | Takes a gap out of the list: `docs/intern/region/region.c.md`, *Functions*. |
| `region_give` | `src/region/region.c` | Gives a piece back: `docs/intern/region/region.c.md`, *Functions*. |
| `region_bump` | `src/region/region.c` | Adds to `used` and lifts `peak`: `docs/intern/region/region.c.md`, *Functions*. |
| `region_take` | `src/region/region_take.c` | Takes a piece: `docs/intern/region/region_take.c.md`, *Functions*. |
| `region_grow` | `src/region/region_take.c` | Makes a piece longer where it is: `docs/intern/region/region_take.c.md`, *Functions*. |
| `region_get_most` | `src/region/region_take.c` | Tells how long the longest piece is: `docs/intern/region/region_take.c.md`, *Functions*. |
| `region_get_held` | `src/region/region_held.c` | Tells how many bytes are in use: `docs/intern/region/region_held.c.md`, *Functions*. |

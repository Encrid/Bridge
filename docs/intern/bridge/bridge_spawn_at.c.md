# src/bridge/bridge_spawn_at.c

This file gives the host its entities in the ranges: `bridge_spawn_at` and `bridge_spawn_in`.
`docs/extern/bridge.h.md`, *bridge_spawn_at*, tells what a host gets.

## No module

A spawn needs no grant, so neither function names a module.
Each claims the world as a write does, and refuses a call from a system or the sink.
An entity that they make is empty and exists at once, as one that `bridge_spawn` hands out.

## Whole or nothing

`place_now` claims each id of the list before it places any: `docs/intern/storage/storage_claim.c.md`.
`take_now` takes the lowest free ids of the range, and gives them back when the range holds too few.
Then it puts `low` of the range back too, since the image holds it: a refused call leaves the same checksum.
`bridge_find_range` gives the range that a module fills its block from, for its record: `src/module/module_record.c`.

## Functions

| Function | Result |
| --- | --- |
| `place_now` | Places each id of the list, or none with a record. |
| `take_now` | Takes `count` ids of a range, or none with a record. |
| `bridge_spawn_at` | Claims the world and calls `place_now`. |
| `bridge_spawn_in` | Claims the world, checks the range, and calls `take_now`. |
| `bridge_find_range` | The place of the range that names a module, plus 1, or 0 for none. |

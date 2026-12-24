# src/bridge/bridge_ranges.c

This file checks the ranges of `bridge_config_t`, and keeps a copy for the world.

## The checks

`take_one` checks one range: its ids lie from 1 to `[budget] entities` minus 1, and its module has the form `namespace:name`.
It copies the name, since the host can free its config once `bridge_create` returns.
The copies are then sorted by their first index, and 2 with 1 first index by their place in the list.
So two neighbours that overlap show each overlap, and each C library names the same pair.

`check_pairs` refuses two ranges that share an index, and two ranges that name one module.
A record names each range by its place in the list of the host, which `slot` keeps.
`range_place` maps that place to the sorted place, for `bridge_spawn_in`.

## Functions

| Function | Result |
| --- | --- |
| `by_first` | Orders two ranges by their first index, then by their place, for `qsort`. |
| `take_one` | Checks and copies one range. 1 with a record. |
| `named_twice` | 1 with a record when a later range names the module of range `k`. |
| `check_pairs` | Fills `range_place`, and refuses an overlap or a module named twice. |
| `bridge_take_ranges` | Copies, sorts and checks each range of the config. 1 with a record. |

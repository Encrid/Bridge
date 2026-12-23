# src/bridge/bridge_cuts.def

This file names each cut of the rules, as `X(name)` in the list of its area, and gives the id `BRIDGE_CUT_ID_<name>` of each one.
Each area has its own list, so the rules of 2 areas add their cuts in 2 places. The id 0 is `none`, and `BRIDGE_CUT_IDS` counts the ids.
`docs/intern/bridge/bridge_cut.c.md` tells how a test build selects a cut.

## The cuts of the relay and of the storage

| Cut | What the test build does with it |
| --- | --- |
| `abi_relay_items` | A list relays as one run of bytes, with no check of its items. |
| `abi_relay_nested` | A refusal in a struct inside a struct does not stop the relay. |
| `abi_relay_undescribed` | A relay carries a field with no old description of its type. |
| `storage_delta_late` | `apply_delta` checks the modules after the join of the sections, and not before it. |
| `storage_keep_block` | A table that enters the list of kept tables gives no bytes back to `[budget] columns`. |
| `storage_resize_dropped` | `apply_resize` does not call `count_dropped`. So a resize of an entity that is not placed counts nowhere. |
| `storage_resize_freed` | `storage_resize_gone` does not call `is_alive`. So it passes an id of the generation after a freed index. |
| `storage_resize_generation` | `apply_resize` checks only the index and the generation. So it counts a resize of the next generation of a freed index as applied. `find_resized` still refuses it, so only the record changes. |
| `storage_run_order` | The barrier takes next the module whose next run has the highest turn, and not the lowest. |

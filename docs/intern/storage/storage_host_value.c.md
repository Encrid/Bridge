# src/storage/storage_host_value.c

This file reads for the host one component of an entity, in each storage layout.
`docs/intern/bridge/bridge_read_value.c.md` claims the world first.

## The steps

1. A room smaller than the type, with a non-null `at`, is refused first, with -1.
2. A singleton takes only the id 0, and gives 1 when it is set. A message type, and the id 0 of another type, give -1.
   Then an id that is not alive, or that nobody got, gives `BRIDGE_READ_DEAD`.
3. `storage_has_type` tells if the live entity holds the type, in each layout, a tag too. 0 when it does not.
4. `get_value` finds the value, and the bytes go to the buffer. A tag and a null `at` copy nothing.
5. A toggle reads the bit of its row, and gives `BRIDGE_READ_OFF` when it is off.

## Functions

| Function | Result |
| --- | --- |
| `is_given` | Whether a module gave the id since the last barrier: the ids of its block before `id_next`. A worker and a lender have none when the host can call. |
| `is_unspawned` | Whether the id is of a block, and no one got it. Only an id with the row `HELD` pays the search of `is_given`, which reads at most the ids given since the last barrier. |
| `find_value` | 1 for a held type, and 0 for a type that the live entity does not hold. `BRIDGE_READ_DEAD` for a dead id. -1 for an id that the type cannot hold. |
| `storage_read_value` | Copies the value, and gives 1, `BRIDGE_READ_OFF`, 0, `BRIDGE_READ_DEAD` or -1 as *The steps* tells. |

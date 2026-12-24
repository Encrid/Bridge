# src/storage/storage_host_cells.c

This file reads for the host each value that storage keeps outside the tables, by entity.
`docs/intern/bridge/bridge_read.c.md` claims the world first.

## The order

The cells come in the order of the entity index, from index 1 up to the highest index in use.
Each cell gives the full id of its entity, with its generation, and a pointer to its value in the shared memory.
A singleton gives one cell with the id 0 when it is set, and none when it is not.
A type of the tables has no cells here, since `bridge_read_column` reads it. A message is on no entity, so it has none too.

## Functions

| Function | Result |
| --- | --- |
| `read_single` | The one cell of a singleton, or none if it is not set. |
| `storage_read_cells` | Fills up to `max` cells, and gives how many the type has. -1 for a type of the tables, and for a message. |

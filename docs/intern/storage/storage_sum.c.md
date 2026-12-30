# src/storage/storage_sum.c

This file adds up each byte of storage, so that a test build can claim that a step wrote nothing.
Outside `BRIDGE_TEST_BUILD` it holds no function.

The sum has the fields of `storage_t`, the shared block with all rows and cells, and the entity index.
It also has the tables, their names and columns, the free lists and the gaps.
The stamps, the references, the husks and the tables of each system are in it too.
It leaves out the memory of a fold but for `folded`, which is 0 for each entity between 2 folds.

A new array of storage that a move can write comes into this sum too.

## Functions

| Function | Result |
| --- | --- |
| `add` | Adds bytes to a sum. An array that this world does not have adds nothing. |
| `add_tables` | Adds what storage knows of its tables. |
| `add_entities` | Adds what it knows of its entities. |
| `sum_storage` | Adds the shared block, the gaps and the tables of each system, and then the other 2. |
| `storage_hold_sum` | Notes the sum, or compares it with the noted one. |

# src/abi/abi_relay_names.c

This file orders the names of the old descriptions of a relay, so that a lookup does not walk all of them.
A save can hold many descriptions with many fields, and a walk for each field would take the product of the two.

If 2 descriptions have the same name, the first one of the host counts.
`docs/intern/schema/schema_names.c.md` tells how the names are sorted.

## Functions

| Function | Result |
| --- | --- |
| `walk_names` | The place of a name by a walk, which only a cut of the test build takes. |
| `abi_find_old_name` | The place of the first description that has the name. It is the count of the descriptions if none has it. |
| `abi_sort_olds` | Fills the list of names and sorts it. |

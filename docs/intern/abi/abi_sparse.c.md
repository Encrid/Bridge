# src/abi/abi_sparse.c

This file picks the term of a sparse set that leads the walk of a system: `docs/extern/bridge_abi.h.md`, *bridge_term_t*.

## The lead

When a selecting term names a table or a toggle, no set leads.
Else the first term of a set of `BRIDGE_AND` or `BRIDGE_CHANGED` leads, and storage matches the table of its set.
Each other term of a set is a test that the module runs for each row. Storage reads it as optional, so it matches no table.

When the first one is of `BRIDGE_AND`, each other term of a set of `BRIDGE_AND` goes to storage as `STORAGE_PROBED`.
Storage then picks the smallest of those sets at each barrier: `docs/intern/storage/storage_spans.c.md`, *The smallest set*.
An observer matches the types of each entity, so its terms stay as they are.
A target term of a sparse set is no term of the walk: it stays as it is, and the list of ids tests it.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A list for each system of the entities that its sets let through, made again at each barrier | Memory and a pass for each row of each set, at each barrier: Fast, Minimal. The module tests the other sets row by row instead. | The tests of rows in the modules cost more than that pass. |

## Functions

| Function | Result |
| --- | --- |
| `get_term` | Copies term `i` and gives its declared type. |
| `selects` | Whether a term selects: `BRIDGE_AND`, `BRIDGE_CHANGED` or `BRIDGE_OR`. |
| `lead_picks` | Whether the term that leads is of `BRIDGE_AND` of a set, so that storage picks the lead. |
| `find_lead` | The index of the term that leads, or the count of terms when the tables lead or no term selects. |
| `abi_lead_sparse` | Turns the other terms of sets into optional or probed ones for storage. Refuses such a term of `BRIDGE_CHANGED`. 1 with a refusal. |

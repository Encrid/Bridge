# src/abi/abi_removed.c

This file keeps the removed values of an observer of `BRIDGE_ON_LEAVE`: `docs/decisions/removed_values.md`.

## The record

Each pending trigger has a record of `removed_size` bytes in `removed`, at the same index.
The record is a mask of 64-bit words, one bit for each term, then the value of each term from a multiple of 8.
A bit is set when storage found a value of the term at the start of the barrier.

`abi_room_removed` sizes the record at `observe`, and bounds `pending_room` by what the spans can hold with it.
So a list that outgrows the spans stops the module, as a list of ids does.

## Functions

| Function | Result |
| --- | --- |
| `get_mask_bytes` | The bytes of the mask for a count of terms: 8 for each 64 terms. |
| `abi_room_removed` | Sizes the records of an observer of `BRIDGE_ON_LEAVE`, and takes their room. 1 with a refusal when memory runs out. |
| `abi_keep_removed` | Copies the values of a trigger into its record. A new trigger with no values gets a record of zeros. |

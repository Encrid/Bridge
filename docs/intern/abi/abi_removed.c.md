# src/abi/abi_removed.c

This file keeps the removed values of an observer of `BRIDGE_ON_LEAVE`.

## The record

Each pending trigger has a record of `removed_size` bytes in `removed`, at the same index.
The record is a mask of 64-bit words, one bit for each term, then the value of each term from a multiple of 8.
A bit is set when storage found a value of the term at the start of the barrier.

`abi_room_removed` sizes the record at `observe`. It sets `pending_room` to the count of triggers with records that the spans can hold.
A record has at least the 8 bytes of its mask, so that room is never more than the room of bare triggers.
So a list that outgrows the spans stops the module, as a list of ids does.

`removed_size` has 64 bits: an optional type that no entity holds can have a size near 2^32, and then no spans hold a record.
Then `pending_room` is 0, and `abi_hear` keeps no values. The module stops at the barrier, so nobody reads such a record.

## Functions

| Function | Result |
| --- | --- |
| `get_mask_bytes` | The bytes of the mask for a count of terms: 8 for each 64 terms. |
| `abi_room_removed` | Sizes the records of an observer of `BRIDGE_ON_LEAVE`, and takes their room. 1 with a refusal when memory runs out. |
| `write_olds` | Writes into the record of a trigger each value that storage found, and sets its bit. |
| `abi_keep_removed` | Keeps the values of a trigger in its record. A new trigger starts from a record of zeros. A trigger heard again keeps its record, and takes each value that storage found this time. |

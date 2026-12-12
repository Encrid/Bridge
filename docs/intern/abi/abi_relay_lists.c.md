# src/abi/abi_relay_lists.c

This file checks the lists of a type at a reload: the heap holds items in the old layout.

## The rule

A reload keeps each list field and string that a type had: dropping one would leave its blocks with no owner.
A list keeps the type of its items and its room, since its blocks hold items of that size.
A list field can move, and a new one can come. `bridge_relay` of a save is not live, so it takes each change.

## Functions

| Function | Result |
| --- | --- |
| `is_same_list` | Tells if two list fields hold items of one type with one room. |
| `abi_check_relay_list` | Refuses a list or a string that a reload drops or changes. 1 with a refusal. |

# src/abi/abi_relay_lists.c

This file checks the lists of a type at a reload: the heap holds items in the old layout.

## The rule

A reload keeps each list field and string that a type had: dropping one would leave its blocks with no owner.
A list keeps the type of its items and its room, since its blocks hold items of that size.
A list field can move, and a new one can come.

`bridge_relay` of a save is not live, so a list can get another room.
The head of the list in the old value tells how many items it holds. `abi_relay_list` carries the head and those items.
It refuses a head that states more items than the old room, or items outside the value, since the relay reads only the value.
It refuses more items than the room of now, since a relay drops no item.
The item type is checked as a field: `docs/intern/abi/abi_relay_fields.c.md`, step 6.

## Functions

| Function | Result |
| --- | --- |
| `is_same_list` | Tells if two list fields hold items of one type with one room. |
| `abi_check_relay_list` | Refuses a list or a string that a reload drops or changes. 1 with a refusal. |
| `abi_relay_list` | Carries the head and the items of a list field of an old value, with the item type of each side. 1 with a refusal. |

# src/abi/abi_relay_lists.c

This file checks the lists of a type at a reload: the heap holds items in the old layout.

## The rule

A reload keeps each list field and string that a type had: dropping one would leave its blocks with no owner.
A list keeps the type of its items and its room, since its blocks hold items of that size.

An array of strings does not get shorter, since each string of its end has a block.
The same holds for a struct with a list at any depth. A field of that type stays, and an array of it does not get shorter. The `list_count` of its type counts the lists of each depth.
No accepted loss changes this.

A list field can move, and a new one can come.

The type of the items can be another record than before, since a reload makes a new record for each type that it changes.
It is the same type if the new record `replaces` the old one, and the old one has no `runs`. A type has `runs` only if this reload lays its values out again.
So an item type can move to another storage layout, or get a constant more.

`bridge_relay` of a save is not live, so a list can get another room.
The head of the list in the old value tells how many items it holds. `abi_relay_list` carries the head and those items.
It refuses a head that states more items than the old room, or items outside the value, since the relay reads only the value.
It refuses more items than the room of now, since a relay drops no item.
The item type is checked as a field: `docs/intern/abi/abi_relay_fields.c.md`, step 6.

## Functions

| Function | Result |
| --- | --- |
| `is_same_item` | Tells if an item type is the one of before: the same record, or the record that replaces it with the same component layout. |
| `is_same_list` | Tells if two list fields hold items of one type with one room. |
| `abi_drop_field` | Says what becomes of a field that goes, or of the end of an array. It is a loss, or 1 with a refusal if it has a list or a string. |
| `abi_check_relay_list` | Refuses a list that a reload would give other items or another room. 1 with a refusal. |
| `abi_relay_list` | Carries the head and the items of a list field of an old value, with the item type of each side. 1 with a refusal. |

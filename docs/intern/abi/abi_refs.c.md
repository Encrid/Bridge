# src/abi/abi_refs.c

This file reads the fields of clear and cascade of a declaration: `docs/decisions/entity_references.md`.

## The list

A field of a struct counts its own fields, times the count of its items, at each depth.
`list_field` writes, for each field of clear or cascade, its offset in the value, shifted left by one, with the low bit set for cascade.
The list goes to the type at `abi_make_type`, which owns it: `docs/intern/storage/storage_holders.c.md`.

## The refusals

`abi_check_refs` refuses a type with such a field when `[budget] references` is `BRIDGE_NONE`.
It refuses a field of cascade in a singleton: nothing destroys a singleton.
A field of keep needs no index, so it passes both.

## Functions

| Function | Result |
| --- | --- |
| `count_in` | How many fields of clear and cascade a layout holds, or of cascade only. |
| `list_field` | Writes the list of one field, from the offset `base` of its struct, and gives the next item. A struct walks its own fields. |
| `abi_check_refs` | Makes the list of the declaration, or refuses it. 1 with a refusal. |

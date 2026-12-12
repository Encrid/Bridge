# src/abi/abi_refs.c

This file reads the fields of references of a declaration: `docs/decisions/entity_references.md`.

## The list

A field of a struct counts its own fields, times the count of its items, at each depth.
`list_field` writes, for each field of clear or cascade, its offset in the value, shifted left by one, with the low bit set for cascade.
A second walk lists the fields that keep after them, for the remap of a clone: `docs/decisions/clone.md`.
`count` counts the first part only. The index of references and its budget read no field that keeps.
The list goes to the type at `abi_make_type`, which owns it: `docs/intern/storage/storage_holders.c.md`.

## The refusals

`abi_check_refs` refuses a type with such a field when `[budget] references` is `BRIDGE_NONE`.
It refuses a field of cascade in a singleton: nothing destroys a singleton.
A field of keep needs no index, so it passes both. A type with only such fields gets a list too.

## Functions

| Function | Result |
| --- | --- |
| `abi_count_in` | How many fields of the kinds in the mask `kinds` a layout holds. `src/abi/abi_lists.c` counts lists with it. |
| `list_field` | Writes the list of one field, from the offset `base` of its struct, into the lister. A struct walks its own fields. |
| `list_refs` | Makes the list: the fields of clear and cascade, then those that keep. 1 with a refusal. |
| `abi_check_refs` | Makes the list of the declaration, or refuses it. 1 with a refusal. |

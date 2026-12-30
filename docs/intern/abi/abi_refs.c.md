# src/abi/abi_refs.c

This file reads the fields of references of a declaration.

## The list

The walk is in `docs/intern/abi/abi_fields.c.md`.
`list_ref` writes, for each field of clear or cascade, its offset in the value, shifted left by one, with the low bit set for cascade.
A second walk lists the fields that keep after them, for the remap of a clone.
`count` counts the first part only. The index of references and its budget read no field that keeps.
The list goes to the type at `abi_make_type`, which owns it: `docs/intern/storage/storage_holders.c.md`.

## The refusals

`abi_check_refs` refuses a type with such a field when `[budget] references` is `BRIDGE_NONE`.
It refuses a field of cascade in a singleton: nothing destroys a singleton.
A field of keep needs no index, so it passes both. A type with only such fields gets a list too.

## Functions

| Function | Result |
| --- | --- |
| `list_ref` | Writes the entry of one reference, and moves the place of the next one. |
| `list_refs` | Makes the list: the fields of clear and cascade, then those that keep. 1 with a refusal. |
| `abi_check_refs` | Makes the list of the declaration, or refuses it. 1 with a refusal. |

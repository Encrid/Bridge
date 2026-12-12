# src/abi/abi_lists.c

This file reads the list fields of a declaration: `docs/decisions/list_fields.md`.

## The list

The walk goes through each field, at each depth of its structs and arrays, as for references: `docs/intern/abi/abi_refs.c.md`.
A string is an entry of 1-byte items and a room of 0. A list states the size of its items and its room.
`abi_make_type` hands the entries to the type, and the type frees them.

## The refusals

With `[budget] heap` at `BRIDGE_NONE`, `abi_check_lists` refuses each type that has a list field or a `bridge_text_t`.
It refuses a list whose items are a struct that holds a string, a list or a reference. A barrier would need a walk of each item.

## Functions

| Function | Result |
| --- | --- |
| `list_one` | Writes the entry of one list or string, and marks a struct of items that holds what a list may not. |
| `list_field` | Writes the entries of one field, whose struct starts at `base`. It walks into a field of a struct. |
| `is_nested` | Writes the list of the declaration, and tells if a list holds what it may not. |
| `abi_check_lists` | Lists the lists and strings of a declaration. 1 with a refusal. |

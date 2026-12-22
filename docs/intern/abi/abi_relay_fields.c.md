# src/abi/abi_relay_fields.c

This file matches the fields of a struct as it was, by name or by an old name, to the fields of what it becomes.
`docs/intern/abi/abi_relay.c.md`, *What each change does*, gives the rules.

## A field matched

For each field of the struct as it was, in order:

1. Name the field by its path: the type, then each field, joined by dots, for example `game:Body.at.z`.
2. Find the field of that name in what the struct becomes, else the one stating it as an old name.
3. Refuse a list or a string that goes or changes: `docs/intern/abi/abi_relay_lists.c.md`.
4. Else, for a field that goes, record a loss.
5. Refuse a field of another type: `docs/extern/bridge_abi.h.md`, *At a reload*.
6. Refuse an enum or a bitmask that is not the type of now, if its width or a constant changed.
7. If the array is now shorter, record its end as a loss.
8. If the field is a struct that this reload changed, match its fields, element by element.
9. Else record a run: the elements that both have, from the old offset to the new one. An element takes `size` of the new field, as the schema laid it out.

What is new in the struct is in no run, so it stays zero.

An old name holds only when the struct as it was has no field of the new name.
Then two old fields never meet in one new field, and a struct that held both keeps its own.
`schema_parse` never lets a field of now also be an old name, so a name and an old name never both match.

A field is of the type that it was if both of these are true:

- It is of the same kind.
- Where it names a declared type, it names a type of that name: the type, what a reload made of it, or an old description.

At a reload, a type that a field holds changes only with the module that declares both types: `docs/intern/abi/abi_replace.c.md`.
That type is declared first, and its own relay refuses a field of another type in it.
For an enum or a bitmask, that relay also refuses another size: `docs/intern/abi/abi_relay.c.md`.

`bridge_relay` reads a value of a save, whose held types can come from another build. No relay of their own ran.
So step 6 checks the old description of an enum or a bitmask against the type of now, with `abi_check_constants`.

Thus a field that holds such a type has the same size, unless it is a struct.
And the match of a struct inside compares the two layouts that the own relay accepted, so it refuses nothing.
It still records the runs and the losses of the rows of the holder.

## Functions

| Function | Result |
| --- | --- |
| `find_field` | The field of a name in what the struct becomes, else the one that states it as an old name, or nullptr. |
| `check_type` | Refuses a field that is not of the type that it was: another kind, or a named type of another name. For an enum or a bitmask from an old description, it also refuses another width or a changed constant. 1 with a refusal. |
| `relay_structs` | Matches a field that is a struct this reload changed, element by element: the same rules, one level down. It refuses nothing. |
| `relay_field` | Matches one field of a struct as it was. 1 with a refusal. |
| `abi_relay_fields` | Matches the fields of a struct as it was to those of what it becomes. 1 with a refusal. |

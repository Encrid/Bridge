# src/abi/abi_description.c

This file writes the description of a type into the room that a module gave to `describe`, or that the host gave to `bridge_describe`.
`src/abi/abi_describe.c` measured the description first, so the room holds it.

## The order

The room starts with a `bridge_description_t`. The rows of the fields follow it, then the rows of the constants at `constants`.
The texts follow the rows, with no zero at their ends, in this order:

1. The name of the type.
2. Its descriptor. A tag has none, so its text has 0 bytes.
3. For each field, its name, then the name of its type, if `abi_field_type` gives one.
4. For each constant, its name.

Each offset counts from `base` of the call: byte 0 of the private memory for a module, as each offset of the seam counts.
For the host, `base` is its buffer, and the description starts at offset 0 of it.
A row is copied with `memcpy`, so its place needs no alignment of the compiler.

## The rows

The declaration gives the kind, the size, the alignment, the storage layout and the `on_destroy` of the type. `on_clone` comes last, after the counts, so a kept description keeps its layout.
It leaves `on_unload` at 0, for each declarer sets it: `docs/extern/bridge_abi.h.md`, *describe*.
A field gives its offset, and its count if it is an array: `docs/intern/schema/schema.h.md`, *schema_field_t*.
A list gives its room in that place.
The kind of a field is its `enum schema_kind`, which has the value of the item of `enum bridge_field_kind`.

A field names a declared type with its namespace. A list of given items names their type, as `int32_t`.

## Functions

| Function | Result |
| --- | --- |
| `put_text` | Copies a text to the next place of the texts, and gives its offset. |
| `write_fields` | Writes a row for each field, with the texts of its name and of its type. |
| `write_constants` | Writes a row for each constant, with the text of its name. |
| `abi_write_description` | Writes the description, its rows and its texts into the room. |

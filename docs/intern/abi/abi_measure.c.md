# src/abi/abi_measure.c

This file measures the description of a type, for `describe` and for `bridge_describe`.
`docs/intern/abi/abi_describe.c.md`, *The size*, tells the order that it counts.

## Functions

| Function | Result |
| --- | --- |
| `abi_get_constants_at` | Where the rows of the constants start, from the start of the room: after the rows of the fields, at a multiple of 8. |
| `abi_field_type` | The name of what a field names: its declared type, the given type of its list items, or null. |
| `abi_measure_description` | How many bytes the description of a type has: the rows, then each text. |

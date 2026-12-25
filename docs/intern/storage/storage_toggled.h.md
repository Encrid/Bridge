# src/storage/storage_toggled.h

This header reads and changes the toggle of 1 entity, by the row that its index gives.
`docs/intern/storage/storage_view.h.md` tells where the bit of a row is.

## Functions

| Function | Result |
| --- | --- |
| `is_off` | Whether the toggle of the row of an entity is off. False for a type that is no toggle. |
| `turn_on` | Turns the toggle of the row of an entity on. It does nothing for an entity that does not have the toggle. |
| `turn_off` | Turns the toggle of the row of an entity off. It does nothing for a type that is no toggle. |

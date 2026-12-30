# src/storage/storage_open.h

This header finds a value that storage is about to write, and marks it as changed in the same step.
A write without the mark is lost for each delta and each filter of changes. So a change, a clone, a resize and a reload all take the place from here.
The references that storage clears have their place already: `docs/intern/storage/storage_ref.h.md`.

## Functions

| Function | Result |
| --- | --- |
| `open_value` | Gives the offset of a value of an entity index, or 0 if it has none. Stamps the type in the table of the entity with the tick of now: `docs/intern/storage/storage_stamp.h.md`. |

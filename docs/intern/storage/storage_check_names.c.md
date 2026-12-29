# src/storage/storage_check_names.c

This file compares the entries of a holder with its fields, for `docs/intern/storage/storage_check_refs.c.md`.

## The checks

Each entity that a field of clear names has 1 entry, with the type of the field, and one of cascade has at most 1. The holder has no other entry.
Without the entry of a field of clear, a destroy of that entity would clear nothing: the field would keep the dead name for good.

A field of clear never names a dead entity, which has no entry, since each barrier clears it: `docs/intern/storage/storage_ref_settle.c.md`.
A field of cascade can name one. A husk keeps the name, and so does a holder that waits for room: `docs/intern/storage/storage_ref_again.c.md`.
Such a name has no entry. An id that such an entity names can come to life later, and still has no entry in a husk. A holder that is no husk gets it at the next barrier.

2 fields of 1 type that name 1 entity share an entry, as in `docs/intern/storage/storage_ref_same.c.md`.
That file counts a dead name too, because its barrier must still clear it. So the 2 files do not share their count.

## Functions

| Function | Result |
| --- | --- |
| `find_first` | Gives the first field of a type that has a name. |
| `is_type_fit` | Tells if each field of a type has its entry, and adds how many entries that is. |
| `storage_check_names` | Tells if the fields of a holder want as many entries as it has. `scratch` holds its types. |

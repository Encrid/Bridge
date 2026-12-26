# src/reload/reload_settle.c

This file ends a reload whose rows moved: `docs/intern/reload/reload_rows.c.md`.

## The holders of a type that moved

A move to another storage layout makes a new type and leaves the struct as it was.
So a type of another module can keep a field of it, and that type is not made anew.
Its field then names the new type, and counts as a user of it.
If not, a later declaration of that type would find a field of a type that is gone, and be refused.
The old type would also stay for as long as that module.

A type that was laid out again has `runs`, and its holders keep the old type.
Such a holder is a type that no module declares, but that a finder or a field of a third type keeps.
Its rows have the old layout, so with the new type Bridge would read past each value.
A type that this reload replaced goes with the old instance, and keeps its fields.

## The end

No type replaces another any more.
A warning names each loss that the reload accepted, with the number of rows that lost something under that name.

## Functions

| Function | Result |
| --- | --- |
| `hold_anew` | Gives each field of one type that names the old type the new one. |
| `give_holders` | Does so for each type that no reload replaced, if the old type was not laid out again. |
| `reload_settle` | Marks that no type replaces another any more. Says each loss that the reload accepted, with its number of rows. |

# src/storage/storage_ref_left.c

This file clears the fields of a holder that names a dead entity and stays.

## A changed holder

A change can give a holder a name that is dead by the end of the barrier.
The settle clears it only after it knows each doomed holder. So an observer hears a doomed one with the names that the last change gave: `docs/intern/storage/storage_ref_close.c.md`, *Why before*.
Such a name is rare, so a barrier with none does not walk its holders a second time.

## A doomed holder that stays

A doomed holder that would become a husk stays as it was when `tables` or `columns` has no room for the husk.
Its fields of clear were left for the round that destroys it: `docs/intern/storage/storage_ref_close.c.md`, *Why before*.
So the end of that round makes each of them 0 that names a dead entity.
A holder that the same round dooms again keeps them, since the next round still tells its value.
The next barrier dooms each holder that stays: `docs/intern/storage/storage_ref_again.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `clear_type` | Clears the fields of one type of a holder, and stamps the column when a field changed. |
| `clear_holder` | Calls `clear_type` for each type that the holder carries. |
| `storage_clear_changed` | Clears the fields of each changed holder that lives, that the barrier applied and that is not doomed. |
| `storage_clear_left` | Clears the fields of each holder that the round dropped and that is not doomed again, and marks it for the next barrier. |

# src/reload/reload_rows.c

This file moves the rows of each type that a reload made in the place of another.

## All the rows or none

A reload makes a new type for a component whose component layout or storage layout changes.
`docs/intern/abi/abi_move.c.md`, *A move to another storage layout*, and `docs/intern/abi/abi_relay.c.md`, *What each change does*, tell when.
The new type takes all the rows of the type that it replaces, or none of them.
The move comes after the `reload` of each new instance has returned, and after the schedule is built again.
Storage first gets each table and each row that the new types need, while each value is still where it was.
Then it places each entity once, writes its value across, and the old type is gone.

If the room cannot be had, nothing has moved, and the reload fails and says why.
The new type is made beside the old one, so for the length of a reload the component is two types.
It counts twice against `[budget] types`.
It counts twice against `[budget] sparse_sets` or `[budget] direct_indexed` too, if both types are kept that way.
Its rows need room where they go, before they leave where they are: `docs/extern/bridge.h.md`, *A reload*.
The observers hear nothing, because no entity gains or loses a component.

## The order around the shutdown

The changes of the `shutdown` name the types of before, so the rows move after it, on each backend.
If the old instances still run, `move_rows` does this:

1. Open the moves, with all the memory that they need: `docs/intern/reload/reload_moves.c.md`.
2. Try the moves: `docs/intern/storage/storage_moving.h.md`, *The try of a move*. A refusal keeps the old instances.
3. End each old instance: `docs/intern/reload/reload_end.c.md`.
4. Check the types again, on the rows of now: `docs/intern/reload/reload_recheck.c.md`.
5. Move the rows.

After step 3, only a change that a `shutdown` queued can refuse the reload. The record then begins with `after the changes of its shutdown`.
Such a refusal stops the modules, as nothing can run the old instances again: `docs/intern/reload/reload_fail.c.md`, *The module stopped*.

If the old instance is gone already, the changes of its `shutdown` were applied before the new one started. Then steps 2 to 4 have nothing to do.

## A move refused

- If a type would stay with the old layout of a field, the reload fails before any row moves: `docs/intern/reload/reload_left.c.md`.
- If there is no memory to carry the values across, the reload fails with "out of memory", and the count of components.
- If `[budget] tables` or `[budget] columns` has no room for the rows, the reload fails with a record that names both keys: `docs/extern/bridge.h.md`, *A reload*.

## After the move

`docs/intern/reload/reload_settle.c.md` ends the reload of each type that moved.

## Functions

| Function | Result |
| --- | --- |
| `try_rows` | Tries the moves, if there are any. 1 and why if they have no room. |
| `make_rows` | Moves the rows. 1 and why if not, with the shutdown as the cause if the old instances ended here. |
| `move_rows` | Does the steps of *The order around the shutdown*. |
| `reload_move_rows` | Checks the types that would stay with an old field, moves the rows of the list, all of them or none, and settles each module. 1 and why if not. |

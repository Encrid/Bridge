# src/storage/storage_refold_room.c

This file finds the room of a move, or of a try.
The move is in `docs/intern/storage/storage_moving.h.md`, *A move*.

## The room of a move

After the fold, `find_room` takes the steps of a barrier for each changed entity.
`storage_fold_moves` first does that on a plan: `docs/intern/storage/storage_plan.h.md`.
If an entity gets the flag `DROPPED` there, the move has no room, and nothing changed. `docs/intern/storage/storage_inside.h.md`, *enum folded*, tells what `DROPPED` is.
If each entity has room, a move does the same steps again on storage itself.

They start from the same state, so they come to the same end. A test build claims that after the second time.
A try ends after the plan.

## Functions

| Function | Result |
| --- | --- |
| `find_room` | Finds a table, room and references for each changed entity. False if one has no room. |
| `plan_moves` | Does that on a plan, and keeps the fold as it was. |
| `storage_fold_moves` | Plans the moves. For a move, it then makes the room. False, with the fold forgotten, if there is none. A try forgets the fold too. |

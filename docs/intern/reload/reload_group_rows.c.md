# src/reload/reload_group_rows.c

This file moves the rows of a group reload as one, and commits the group.
`docs/intern/reload/reload_rows.c.md`, *All the rows or none*, tells how one move works.
It includes `src/bridge/bridge_inside.h` and `src/reload/reload.h`.

## One move for the list

A group reload gathers the moves of every member into one array, and hands it to `storage_convert` once.
So every changed type of the list moves together, all of them or none.
A type that more than one member declares is superseded once, by the first member that declares its new layout.
The others join that new type, so `moves_here` skips it for them, and the array holds one move for it.
The refusal for want of room tells how many moves the array holds. So it counts each type once.

## The commit

The commit swaps each old for its new.
A stopped world refuses each group, as a group names 2 modules or more: `docs/intern/bridge/bridge_inside.h.md`. So the commit resumes nothing.
It runs only after the schedule and the move have both passed, so it does not fail.

## Functions

| Function | Result |
| --- | --- |
| `moves_here` | Whether type `j` of member `i` replaces another, and no earlier member declares it. |
| `add_moves` | Writes the moves of one member into the array, and gives how many. With no array, it only counts them. |
| `do_moves` | Takes room for the moves of the list, and hands them to `storage_convert`. Gives `STORAGE_NO_MEMORY` if there is no room. |
| `reload_move_group` | Gathers the moves of the list, moves them once, then settles each member. 1 and why if not. |
| `reload_commit_group` | Swaps each old for its new. |

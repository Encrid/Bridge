# src/reload/reload_group.c

This file reloads a list of modules as one, between phases.
`bridge_reload` sends a list of more than one here: `docs/intern/bridge/bridge_calls.c.md`, *Functions*.
It includes `src/bridge/bridge_inside.h` and `src/reload/reload.h`.

## As one

The list is replaced at one barrier, or not at all.
Every member must run on a backend that holds both instances at once, or Bridge refuses the list and names the member.
Bridge marks each old as regrouping before any new instance starts.
A list that names a module a second time, also with another version, is refused first: `docs/intern/reload/reload_order.c.md`, *A module named twice*.

So a member that supersedes a shared type does not read another member of the list as a rival declarer.
A member that started keeps the types that it declared or found. Its old names it in `anew`, so a later member cannot change such a type.
`docs/intern/reload/reload_order.c.md` and `docs/intern/reload/reload_lead.c.md` tell in which order the members start.

## The order of the steps

1. It puts the members in the order of their load, validates each one and marks each old as regrouping. Then it puts the finders last.
2. It grows the share of each member. Then it applies what waits: `docs/intern/reload/reload_waiting.c.md`.
3. It records and starts each new instance beside its old.
4. It checks the schedule once, for the whole list.
5. It tries the move of the rows once, for every changed type of the list.
6. It ends each old instance, and then moves the rows: `docs/intern/reload/reload_rows.c.md`, *The order around the shutdown*.
7. Each new instance takes the place of its old one, at a single barrier.

A failure before step 6 undoes every new instance, gives the growth of each share back, clears the marks, and keeps every old.
A failure in step 6 undoes them too, and stops every module of the list. A barrier follows, as after such a reload of 1 module.
A stopped world takes the list if it has the module that stopped it. Then step 7 lets the world run again, before the barrier.

Then `group_fail` builds the schedule again, so each level is the level of the last schedule without the new instances.
A refused build, or a move of rows that failed after a build, leaves other levels, and the next phase would run them.

Each undo first calls the `shutdown` of a new instance whose `reload` gave 0: `docs/intern/reload/reload_fail.c.md`, *The new instance taken out*.

The member whose start failed is undone at once. First, the log ring of its new instance is drained, when that instance has its private memory. Then a record says why, and the undo follows.
A member whose `reload` failed gets no `shutdown`, so only this step gives its lines. Then `group_fail` undoes each member that started, the last one first: `docs/intern/storage/storage_ids_back.c.md`, *The order*.
`docs/extern/bridge.h.md`, *bridge_reload*, tells what a caller sees.

## Functions

| Function | Result |
| --- | --- |
| `validate_group` | Checks each member. Refuses a non-side-by-side module, or a module that 2 members name. Marks each old as regrouping, and gives the members their last order. |
| `start_members` | Records and starts each new instance beside its old. At the first start that fails, it gives the lines of that instance to the sink, refuses the member and undoes it. Gives how many started. |
| `group_fail` | Undoes the started members, clears every mark, builds the schedule again, frees the list, and gives 1. If the old instances ended, it runs a barrier. |
| `commit` | Checks the schedule, moves the rows, and puts each new instance in its place. 1, with a record, if one of these fails. |
| `bridge_reload_group_now` | Validates, starts and commits the list, at one barrier. |

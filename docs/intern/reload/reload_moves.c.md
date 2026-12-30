# src/reload/reload_moves.c

This file gathers the moves of a reload: 1 for each type that a new instance made in the place of another.
`docs/intern/reload/reload_rows.c.md`, *All the rows or none*, tells what a move is for.

## The move of a type

A move copies each value whole: as many bytes as the shorter of the two types has.
Where the component layout changed, it copies the value field by field, in the runs that `declare` worked out: `src/abi/abi_relay.c`.

## One move for the list

A reload of a list gathers the moves of every member into one array. So every changed type of the list moves together, all of them or none.
A type that more than one member declares is superseded once, by the first member that declares its new layout.
The others join that new type, so `reload_moves_here` skips it for them, and the array holds one move for it.

The config of that first member states the losses that the reload accepts for the type.
The refusal for want of room tells how many moves the array holds. So it counts each type once.

## Functions

| Function | Result |
| --- | --- |
| `set_move` | Writes the move of the rows of a type to the type made in its place: the whole value, or the runs of `declare`. |
| `reload_moves_here` | Whether type `j` of member `i` replaces another, and no earlier member declares it. |
| `add_moves` | Writes the moves of one member into the array, and gives how many. With no array, it only counts them. |
| `reload_refuse_move` | Writes why the rows of `count` components did not move. The values have no memory or no room. Gives 1, or 0 for `STORAGE_MOVED`. |
| `reload_open_rows` | Gathers the moves of the list and opens them. With no move, it takes nothing. 1 and why if there is no memory. |

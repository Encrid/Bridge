# src/storage/storage_moving.h

This header declares what the files of a move share.
A move writes the rows of a component again as another type, at a reload.

## A move

A reload moves a component when its `declare` states another storage layout, or another component layout.
The reload makes a type for what the component becomes, beside the type it is.
`src/reload/reload_moves.c` then opens a move for each such type with `storage_open_moves`.
For each move, the runs say which bytes of the old value become which bytes of the new value.
The runs are the whole value, or field by field where the component layout changed.

A move is all of the rows or none:

1. Storage takes the memory of the move.
2. It folds what each entity that carries a moved type will carry, and moves nothing.
3. It finds a table for each entity, and room in it, before any value moves.
4. If it cannot have the room, it forgets the fold, moves nothing, and gives `STORAGE_NO_ROOM`.
5. Otherwise it places each entity once, and writes each value across.

During a reload, the old and the new type both count and both take room: `docs/intern/reload/reload_rows.c.md`, *All the rows or none*.

What a move does to the values:

| From, to | The values |
| --- | --- |
| Any layout, to a layout that is not a singleton | Each entity that carries the component keeps its value. As a toggle, each row is on. |
| Any layout, to a singleton | With no carrier, the singleton has no value. With one carrier, its value becomes the value of the singleton. |
| A toggle, to a type that is also a toggle | A row that is off stays off. |
| A toggle, to another layout | A row that is off moves as the others do, with its value. |

`src/abi/abi_move.c` refuses the moves that storage does not do, before storage gets them.
`docs/intern/abi/abi_move.c.md` lists them.
It also refuses a move out of a toggle with rows that are off, unless the reload accepts that loss.

## The try of a move

Beside an old instance that still runs, the moves are tried first: `docs/intern/bridge/bridge_reload.c.md`, *Two instances at once*.
A try does steps 2 and 3 on copies: `docs/intern/storage/storage_plan.h.md`. No change waits then: `docs/intern/reload/reload_waiting.c.md`.

After the try, the old instance shuts down. Only a change that this shutdown queues can then leave the moves without room.
The try and the move both take their memory from the one block of step 1. So no call of the system can fail between them.

## Types

### storage_moving_t

The moves of 1 reload, `struct storage_moving`.

| Field | Content |
| --- | --- |
| `c` | The moves, with `had` and `was`: `docs/intern/storage/storage_inside.h.md`. |
| `plan` | The copies of a plan: `docs/intern/storage/storage_plan.h.md`. |
| `sum` | In a test build, the sum of storage before a try. |

## Functions

| Function | Result |
| --- | --- |
| `storage_fold_carriers` | Folds the moves: `docs/intern/storage/storage_refold.c.md`, *Functions*. |
| `storage_fold_moves` | Folds the moves and finds their room: `docs/intern/storage/storage_refold_room.c.md`, *Functions*. |

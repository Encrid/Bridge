# src/module/module_slices.c

This file gives the split systems of a module their slices, and makes the room that the workers need.

## The slices

Each split system gets a slot of `slice_t` for each slice. Slot 0 holds the function of the instance of the module.
`docs/intern/module/module_workers.c.md` fills the function of each other slot.

## The room

The room comes before the first worker, since a lack of memory must refuse the start, and never stop a phase.

- The lists of the slots may not move while a slice reads them: `docs/intern/abi/abi_find.c.md`, *The room of the slots*.
- Each worker is 1 more job of a level: `docs/intern/schedule/schedule_slices.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `make_room` | Takes the list of the workers and the room of the slots, and grows the room of a dispatch. False if the memory is short. |
| `module_take_slices` | Gives each split system its slots of `slice_t`, then makes the room. 1 if a system splits, 0 if none, -1 if the memory is short. |

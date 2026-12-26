# src/abi/abi_find.c

This file answers `find`, which hands a module a slot for a type it did not declare.
`docs/extern/bridge_abi.h.md`, *find*, tells what a module gets.

## The slot

`abi_find` reads the lookup as `describe` does, and finds the type by its name or its index.
A type of another namespace with no grant of the module gives no slot, as a declare of it would be refused.
A type that the module holds already gives its slot again.

A new type goes after the slots of the module, as an asked type: `ask_found` puts it there.
Its policy is 0 until the module declares the type, as no declare states 0.
So an unload knows that the slot is found, and applies no policy.
It counts as a user of the type, not a declarer. So the type outlives its last declarer while a module finds it.
It states nothing of the layout, so the layout stays the one its declarers gave.

## Asked types

A slot changes the span region of the module, and only a barrier lays it out. So an asked type is no slot yet.
`declared_count` counts the slots, and `asked_count` counts the asked types after them.
`found_count` counts the last slots, which came from an ask in a phase. An image holds them: `docs/intern/storage/storage_restore_found.c.md`.

`abi_hold_asked` makes slots of the asked types, and marks the layout as moved, so the barrier lays the region out.
The barrier calls it for each module with work, before the publish. In `init` and `reload`, `abi_find` calls it at once.
`find_slot` meets an earlier ask among the asked types, so a type is asked for once.

## The room of the slots

The slices of a split module read the lists of the slots while another system of the module asks for a type. A list that grows then would free what a slice reads.
So a module with workers takes the room for each type of `[budget] types` and 1 more at its start: `docs/intern/module/module_slices.c.md`. A `find` in a phase then moves no list.

That is 13 bytes for each type: a pointer, a policy and a flag. With 1024 types, such a module takes 13 KiB. A module with no slices takes only what it uses.
`slot_room` counts the slots that the lists have room for, and `abi_grow_slots` does nothing if they fit.

2 modules can ask for 1 type at once, on 2 threads. So the count of the users of a type is atomic.

## Functions

| Function | Result |
| --- | --- |
| `find_slot` | Where the type is among the slots and the asked types of the module, or their count. |
| `ask_found` | Puts the type after the asked types of the module, as a user of it. |
| `abi_hold_asked` | Turns the asked types of the module into slots. |
| `abi_grow_slots` | Makes the room of a module for `n` slots, if it has less. Gives false if there is no memory. |
| `abi_find` | The slot of the type, or `BRIDGE_NO_SLOT`. 1 with a refusal. |

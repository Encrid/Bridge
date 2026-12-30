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
A new type with no room in the spans is refused, and nothing asks for it: `docs/intern/abi/abi_spans.c.md`.
`find_slot` meets an earlier ask among the asked types, so a type is asked for once.

In a `shutdown`, `ending` of the module is set, and nothing asks: no barrier comes that makes a slot. So full spans fail no `shutdown`.

## The room of the slots

A phase takes no memory: `docs/intern/inside.h.md`, *Nothing is allocated in a phase*. So a `find` in a phase has its room already.
A module holds each type in 1 slot at most, and a world has at most `[budget] types` types. So `abi_make_slots` takes that many slots and 1 more, once, in the record of the module: `docs/intern/module/module_record.c.md`.
The lists then never move. So the slices of a split module can read them while another system of the module asks for a type.

A slot is 13 bytes: a pointer, a policy and a flag. The 2 sets of `writable` add 1 bit each. So a module takes 13.25 bytes for each type of `[budget] types`, and 13 more: 13581 bytes with 1024 types.

2 modules can ask for 1 type at once, on 2 threads. So the count of the users of a type is atomic.

## Functions

| Function | Result |
| --- | --- |
| `find_slot` | Where the type is among the slots and the asked types of the module, or their count. |
| `ask_found` | Puts the type after the asked types of the module, as a user of it. |
| `abi_hold_asked` | Turns the asked types of the module into slots. |
| `abi_make_slots` | Makes the room of a module for a slot of each type that the world can have, and its 2 sets of `writable`. Gives false if there is no memory. |
| `abi_find` | The slot of the type, or `BRIDGE_NO_SLOT`. 1 with a refusal. |

# src/abi/abi_declare.c

This file gives `declare(at) -> slot`, the entry by which a module declares a type.

## The steps

1. Copy the `bridge_declaration_t` out of the scratch arena, at the offset that the module gave.
2. Refuse the call if it is not in the first call of the module: `init`, or `reload` at a reload.
3. Find the name and the descriptor in the scratch arena, and copy the name. A tag has no descriptor.
4. Make room for one more slot of the module, and for the set of the types that it may write.
5. Refuse what the declaration may not state: `docs/intern/abi/abi_stated.c.md`.
6. Decide what becomes of an earlier type of that name: `docs/intern/abi/abi_replace.c.md`.
7. If no type of that name is there, make one: `docs/intern/abi/abi_make.c.md`.
8. Give the slot of the module for the type.

The declaration is copied because a module can put it at any offset, aligned or not.
`abi_check_name` refuses a name that is empty or too long: `docs/extern/bridge_abi.h.md`, *A declaration*.
Step 4 has all its memory before anything is made that would have to be unmade.
If a piece is missing, the call is refused for want of memory.

## The slots

`declare` is idempotent: `docs/extern/bridge_abi.h.md`, *declare*.
A module that declares a type again gets the slot that it has.
So no entry finds the slot of a type: `declare` does it.
`describe` finds a type by its name, and gives no slot: `docs/intern/abi/abi_describe.c.md`.

A new slot keeps three things: the type, the `on_unload` policy that the module stated, and whether the module may write the type.
The slot does not keep `on_destroy` or `on_clone`: `docs/intern/abi/abi_on_destroy.c.md`, *One on_destroy for each type*.
A module may write a type of its own namespace, and a type that a write grant names.
If it may, storage records it: that gives the module a stake in an entity that carries the type.
`storage_let_keep` tells storage whether a destroy keeps the type, and whether a clone copies it: `docs/intern/storage/storage_husk.c.md`, *The types that a husk keeps*.
The type counts one more declarer, and the world notes in `layout_moved` that a declaration changed.

A module can declare a type that it found first: `docs/intern/abi/abi_find.c.md`, *The slot*.
It keeps the slot, whose policy was 0. If the declaration makes a new type, the slot goes to it: `docs/intern/abi/abi_found.c.md`. The type then counts a declarer more and a user less, so an unload treats it as a type that the module only declared.

## Functions

| Function | Result |
| --- | --- |
| `read_stated` | Copies the declaration and its name out of the scratch arena. 1 with a refusal, also outside the first call. |
| `abi_make_slots` | Makes room for one more slot of the module after its asked types, and for the set of the types that it may write. 1 with a refusal if there is no memory. |
| `abi_may_hold` | Whether a module may write a type, or only hold it to read. It may do both in its own namespace and by a grant of `write`. A grant of `read` lets it read. |
| `take_slot` | The slot of the module for the type: the slot that it had, or a new one. A slot of `find` becomes a declared one. A new declared slot also calls `storage_let_keep`, with `keep` true for a type of `BRIDGE_ON_DESTROY_KEEP`, and `copied` true for one of `BRIDGE_ON_CLONE_COPY`. |
| `abi_declare` | `declare(at) -> slot`. |

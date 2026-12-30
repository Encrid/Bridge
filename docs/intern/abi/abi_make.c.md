# src/abi/abi_make.c

This file makes a declared type.
It has everything that the type needs before it keeps any of it: `docs/intern/say/say.h.md`, *Out of memory*.

## The steps

1. Read and lay out the descriptor: `docs/intern/abi/abi_layout.c.md`.
2. Have the record of the type, its name, and room for the types its fields name.
3. Have a place for the type among the types of the world, and in the list of `describe`.
4. Ask storage to declare the type, with its size, its alignment and its storage layout.
5. Have its zero value. If there is no memory for it, storage forgets the type again.
6. If a piece is missing, free what was had, and refuse the type: `docs/intern/abi/abi_unmade.c.md`.
7. If not, keep the type among the types of the world, with what the declaration stated. Give storage its references and its lists.
8. Make the list of `describe` again: `docs/intern/abi/abi_listed.c.md`.

The zero value is `size` zero bytes: what an attach with `BRIDGE_ZEROED` copies.
A tag has no bytes, so its zero value is one byte that nothing reads.
It comes after storage, because only storage knows if `[budget] columns` has room for the type. So a type that has no room there is refused before Bridge asks for that much memory.
The types that the fields name are no more than the fields, so the room for them is one a field.

## A type kept

The type keeps the copy of its descriptor that the parse made.
It keeps the `on_destroy` of the declaration: `docs/intern/abi/abi_on_destroy.c.md`, *One on_destroy for each type*.
It keeps its `on_clone` too: `docs/intern/abi/abi_on_clone.c.md`, *One on_clone for each type*.

If the type replaces a type at a reload, the old type is marked `superseded`, and the new type keeps it in `replaces`.
It stays so until the new type goes: `docs/intern/module/module_types.c.md`, *The steps*. 2 members of a group can declare the new type, so the end of 1 member does not decide it.
The type keeps the list of its lists and strings in `lists` and `list_count`, and frees it: `docs/intern/abi/abi_lists.c.md`.
The new type holds each declared type that one of its fields names.
It counts as a user of each such type, for as long as it is there.

## Functions

| Function | Result |
| --- | --- |
| `alloc_type` | A new declared type with its name, and room for the types its fields name. Also its place among the types of the world and in the list of `describe`. |
| `take_room` | Asks storage to declare the type, and then has its zero value. If storage has no room, the type has no `type` of storage and no zero value. With no memory for the zero value, storage forgets the type, the type is freed, and the result is nullptr. |
| `hold_named` | Holds each declared type that a field of a type names, and counts the type as one of their users. |
| `keep_type` | Keeps a made type among the types of the world, with what its declaration stated, and hands storage its references and lists. It holds each declared type that a field of it names. |
| `abi_make_type` | Makes the type that a declaration states. 1 with a refusal. |

`alloc_type` gives nullptr, with nothing kept, if there is not the memory for all of it.

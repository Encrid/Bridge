# src/abi/abi_describe.c

This file gives `describe(at) -> size`, the entry that copies what a type is into the scratch arena of a module.
`docs/extern/bridge_abi.h.md`, *describe*, tells what a module gets.

## The steps

1. Read the `bridge_lookup_t` at `at`, by a copy.
2. With a name, refuse a name of more than 127 bytes, and a name outside the scratch arena.
3. Refuse a room outside the scratch arena, and a room that is not at a multiple of 8.
4. Find the type: by its index in the list of the world, or by its name.
5. With no type, give 0.
6. Measure the description. Give its size, and write it only if the room holds it.

The lookup is copied, since a module may place it at an offset with no alignment.
The checks of the steps 2 and 3 come before the search, so a refusal does not depend on the types of the world.
A room of 0 bytes is in the scratch arena when its offset is. Thus a module asks for the size with an `out_len` of 0.

## The search

The list is sorted by name: `docs/intern/abi/abi_listed.c.md`.
An index below the length of the list gives one type. Each other index gives none.
`declare` refuses a name with a zero byte, so such a name finds no type: `docs/intern/abi/abi_stated.c.md`.
Else the name is copied with a zero at its end, and found by a binary search.

## The size

After the `bridge_description_t` come the field rows, then the constant rows, then the texts.
The rows of the constants start at the next multiple of 8, since a `bridge_constant_t` holds a 64-bit value.
The texts are the name of the type and its descriptor. Then come the name of each field and of its type, then the name of each constant.
`src/abi/abi_measure.c` counts the size in 64 bits, for this entry and for `bridge_describe`. A size above `out_len` writes nothing, thus no write passes the room.

## Limits

The result of the entry has 32 bits, and so has each place in a description. So `describe` gives 4294967295 for a longer one, which fits in no room.
`bridge_describe` gives -1 for it.
A description has at most about 32 times the bytes of its descriptor. Thus that needs a descriptor, and a scratch arena, of more than 128 MiB. No claim makes one: Bridge keeps more than 10,000,000 fields for it.

## Functions

| Function | Result |
| --- | --- |
| `abi_read_lookup` | Copies the lookup out of the scratch arena, and checks its name. 1 with a refusal that names the entry: `describe` or `find`. |
| `check_room` | Checks that the room of `describe` lies in the scratch arena, at a multiple of 8. 1 with a refusal. |
| `abi_find_described` | The type that the lookup names, by its index or by its name. Null if there is none. |
| `abi_describe` | `describe(at) -> size`: the size of the description, or 0 if no type is found. 1 with a refusal. |

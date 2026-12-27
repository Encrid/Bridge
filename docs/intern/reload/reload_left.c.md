# src/reload/reload_left.c

This file refuses a reload that would leave a type with the old layout of its field. It serves one module and a group.

## Why no type may keep an old layout

`docs/extern/bridge_abi.h.md`, *When a type changes*, states the rule. After a reload, the name of a type gives the new layout.
A type that no new instance declared again would still have rows of the old one. The module that uses it could read its own struct.

But each reader that goes by the names would take other bytes for the field, with no error. `bridge_relay` and the inspector of a host are such readers.
So after a reload, no type that stays has a field of a type that was laid out again and replaced.

## What stays

`find_held` gives `level` 1 to each type that a module holds after the reload: each one that it declares, found or asks for.
It takes the new instances in the place of the old ones. Then `reload_reach` gives a level to each type below those: `docs/intern/reload/reload_lead.c.md`.
A type with level 0 goes with the old instance, so it never blocks a reload.

The check comes after each new instance has declared its types, and before any row moves. So a refusal leaves the world as it was.
The type in the record is the one right above the change. The developer declares it again in a module of the reload.

## Functions

| Function | Result |
| --- | --- |
| `hold` | Gives level 1 to the types of a module. |
| `is_replaced` | Whether a module is an old instance of the reload. |
| `find_held` | Gives a level to each type that stays, and 0 to the others. |
| `get_relaid` | The type of a field of `c` that this reload laid out again and replaced, if `c` stays. Else nullptr. |
| `reload_check_left` | 1 with the reason in `err` if a type would keep an old layout, else 0. |

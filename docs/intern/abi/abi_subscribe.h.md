# src/abi/abi_subscribe.h

This header gives what the files that register a system or an observer share.
A system and an observer are each a query and a function, so one registration serves both.

## Types

| Type | Content |
| --- | --- |
| `subscribing_t` | A system or an observer being registered. |

### subscribing_t

| Field | Content |
| --- | --- |
| `m` | The module that registers. |
| `name_at`, `name_len` | Where the module put the name. |
| `terms_at`, `count` | The terms, each a `bridge_term_t`. |
| `changes_at`, `change_count` | The slots of what it attaches or detaches, each a `u32`. |
| `before_at`, `before_count` | The slots of the systems before it, each a `u32`. |
| `phase` | The phase that a system named, or for an observer the phase past the last of the deployment. |
| `events` | Zero for a system, and the events for an observer. |
| `slot` | The slot that it gets: how many systems the module has so far, or how many observers. |
| `what` | `system` or `observer`, as a refusal says it. |
| `name` | The name, copied. |
| `terms`, `changes`, `before` | The terms, the changes and the slots of `before`, found in the scratch arena. A module can put them at any offset. |
| `of` | The term being read, as a refusal names it. |
| `s` | The system that is made of it. |
| `asked` | What storage is asked: one `storage_term_t` for each term. |
| `idle` | What a system states for a phase with no row: an item of `enum bridge_idle`, or what the module wrote. Zero for an observer. |
| `run` | `BRIDGE_RUN_SHARED` or `BRIDGE_RUN_EXCLUSIVE` as the module stated it, or another value it wrote. Zero for an observer. |

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `abi_check_subscriber` | `src/abi/abi_subscriber.c` | Checks what a registration states: `docs/intern/abi/abi_subscriber.c.md`, *Functions*. |
| `abi_alloc_subscriber` | `src/abi/abi_subscriber_room.c` | Has the memory of a registration: `docs/intern/abi/abi_subscriber_room.c.md`, *Functions*. |
| `abi_free_subscriber` | `src/abi/abi_subscriber_room.c` | Frees what a refused registration had: `docs/intern/abi/abi_subscriber_room.c.md`, *Functions*. |
| `abi_check_term` | `src/abi/abi_term.c` | Checks one term: `docs/intern/abi/abi_term.c.md`, *Functions*. |
| `abi_check_member` | `src/abi/abi_group.c` | Checks a member of a group: `docs/intern/abi/abi_group.c.md`, *Functions*. |
| `abi_room_removed` | `src/abi/abi_removed.c` | Sizes the removed values of an observer: `docs/intern/abi/abi_removed.c.md`, *Functions*. |
| `abi_check_heard` | `src/abi/abi_message.c` | Checks a term against messages: `docs/intern/abi/abi_message.c.md`, *Functions*. |
| `abi_check_groups` | `src/abi/abi_group.c` | Checks the groups of the terms: `docs/intern/abi/abi_group.c.md`, *Functions*. |
| `abi_check_targets` | `src/abi/abi_target.c` | Checks the target terms of a system: `docs/intern/abi/abi_target.c.md`, *Functions*. |
| `abi_lead_sparse` | `src/abi/abi_sparse.c` | Picks the set that leads: `docs/intern/abi/abi_sparse.c.md`, *Functions*. |
| `abi_check_idle` | `src/abi/abi_idle.c` | Checks `idle`: `docs/intern/abi/abi_idle.c.md`, *Functions*. |
| `abi_check_run` | `src/abi/abi_idle.c` | Checks `run`: `docs/intern/abi/abi_idle.c.md`, *Functions*. |
| `abi_check_before` | `src/abi/abi_before.c` | Checks the list of `before`: `docs/intern/abi/abi_before.c.md`, *Functions*. |
| `abi_read_before` | `src/abi/abi_before.c` | Reads the slots of `before`: `docs/intern/abi/abi_before.c.md`, *Functions*. |
| `abi_read_phase` | `src/abi/abi_phase.c` | Finds the phase of a system: `docs/intern/abi/abi_phase.c.md`, *Functions*. |
| `abi_subscribe` | `src/abi/abi_subscribe.c` | Registers a system or an observer: `docs/intern/abi/abi_subscribe.c.md`, *Functions*. |
| `abi_was_off` | `src/abi/abi_switch.c` | Whether the system that a reload replaces was off: `docs/intern/abi/abi_switch.c.md`, *Functions*. |

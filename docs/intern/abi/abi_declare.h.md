# src/abi/abi_declare.h

This header gives what the files that declare a type share.
These files check the type, make it, and lay it out again at a reload.

## Types

| Type | Content |
| --- | --- |
| `abi_others_t` | The other loaded modules that declare a type, in `text`, written as the end of a refusal. |
| `declaring_t` | A type being declared. |
| `relaying_t` | A struct being laid out again at a reload. |
| `relay_at_t` | Where in a value a struct is being matched. |
| `field_walk_t` | A walk of the fields of a layout: the mask `kinds`, the function `found`, or none to count, and its `ctx`: `docs/intern/abi/abi_fields.c.md`. |
| `list_lister_t` | Where the walk of lists writes each `storage_list_t` in `out`, how many `n` it wrote, and `nested`: an item holds what a list may not. `docs/intern/abi/abi_lists.c.md`. |

`abi_others_t` names the modules because a host needs to know them: to unload them is what lets the layout of a component change.

### declaring_t

| Field | Content |
| --- | --- |
| `m` | The module that declares. |
| `d` | What the module stated. |
| `desc` | The descriptor, in the scratch arena. |
| `text` | The copy of the descriptor that the parse made, until the type keeps it. |
| `name` | The name, copied. |
| `bare` | Where the namespace ends in `name`: the colon. |
| `print` | The fingerprint of the descriptor and of the kind. |
| `c` | The type that has that name already, and then the type declared. |
| `was` | At a reload, the type of that name that this one replaces. |
| `s` | The layout, read from the descriptor. |
| `refs` | The fields of references of the layout, as a `storage_refs_t`: `docs/intern/abi/abi_refs.c.md`. |
| `lists` | The lists and strings of the layout, as a `storage_lists_t`: `docs/intern/abi/abi_lists.c.md`. |

### relaying_t

| Field | Content |
| --- | --- |
| `m` | The module that reloads. |
| `type` | The type that changes. |
| `rows` | How many rows hold a value of it. |
| `runs`, `run_count` | The runs of bytes carried over. |
| `run_room` | How many runs `runs` has room for. It doubles, so many runs take no copy for each. |
| `lost`, `lost_len` | By name, what goes and this reload does not accept. |
| `short_of` | There was no memory for a run. |
| `live` | The rows are in storage, so a list field must stay as it was: `docs/intern/abi/abi_relay_lists.c.md`. False for `bridge_relay`. |
| `bytes` | The old value of `bridge_relay`, whose list heads give the count of items. nullptr at a reload. |

### relay_at_t

| Field | Content |
| --- | --- |
| `was` | The fields of the struct as it was. |
| `is` | The fields of what the struct becomes. |
| `from` | Where the struct is in a value as it was. |
| `to` | Where the struct is in the value as it will be. |
| `path` | The name of the struct, as a refusal names it. |

## Constants

| Constant | Value |
| --- | --- |
| `ABI_STORAGE_COUNT` | `BRIDGE_MESSAGE + 1`: the count of the names of `ABI_STORAGE_NAMES`, 1 for each value of `enum bridge_storage`. |
| `ABI_STORAGE_NAMES` | The name of each storage layout as a refusal says it, by `enum bridge_storage`: a table, a sparse set, a toggle, direct-indexed, a singleton, a message. `src/abi/abi_moved.c` defines it. |

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `abi_hash_text` | `src/abi/abi_stated.c` | The fingerprint of a text: `docs/intern/abi/abi_stated.c.md`, *Functions*. |
| `abi_is_same_layout` | `src/abi/abi_layout.c` | Whether a declaration matches its type: `docs/intern/abi/abi_layout.c.md`, *Functions*. |
| `abi_is_listed` | `src/abi/abi_names.c` | Whether a list holds a name: `docs/intern/abi/abi_names.c.md`, *Functions*. |
| `abi_is_foreign` | `src/abi/abi_names.c` | Whether a name is foreign: `docs/intern/abi/abi_names.c.md`, *Functions*. |
| `abi_find_type` | `src/abi/abi_names.c` | Finds a type that a field names: `docs/intern/abi/abi_names.c.md`, *Functions*. |
| `abi_say_others` | `src/abi/abi_names.c` | Names the other declarers: `docs/intern/abi/abi_names.c.md`, *Functions*. |
| `abi_accepts` | `src/abi/abi_relay_run.c` | Whether a reload accepts a loss: `docs/intern/abi/abi_relay_run.c.md`, *Functions*. |
| `abi_walk_fields` | `src/abi/abi_fields.c` | Finds each field of some kinds: `docs/intern/abi/abi_fields.c.md`, *Functions*. |
| `abi_count_in` | `src/abi/abi_fields.c` | How many fields of some kinds a layout holds: `docs/intern/abi/abi_fields.c.md`, *Functions*. |
| `abi_check_lists` | `src/abi/abi_lists.c` | Finds the list fields of a declaration: `docs/intern/abi/abi_lists.c.md`, *Functions*. |
| `abi_add_run` | `src/abi/abi_relay_run.c` | Records a run: `docs/intern/abi/abi_relay_run.c.md`, *Functions*. |
| `abi_say_lost` | `src/abi/abi_relay_run.c` | Records a loss by name: `docs/intern/abi/abi_relay_run.c.md`, *Functions*. |
| `abi_drop_field` | `src/abi/abi_relay_lists.c` | Records a field that goes as a loss, or refuses it: `docs/intern/abi/abi_relay_lists.c.md`, *Functions*. |
| `abi_check_relay_list` | `src/abi/abi_relay_lists.c` | Refuses a list that a reload changes: `docs/intern/abi/abi_relay_lists.c.md`, *Functions*. |
| `abi_relay_list` | `src/abi/abi_relay_lists.c` | Carries the head and the items of an old list: `docs/intern/abi/abi_relay_lists.c.md`, *Functions*. 1 with a refusal. |
| `abi_find_holder` | `src/abi/abi_moved.c` | Finds a type that holds `c`: `docs/intern/abi/abi_moved.c.md`, *Functions*. |
| `abi_forget_runs` | `src/abi/abi_relay_run.c` | Forgets how a type is laid out again: `docs/intern/abi/abi_relay_run.c.md`, *Functions*. |
| `abi_refuse_lost` | `src/abi/abi_move.c` | Refuses the losses that rows make: `docs/intern/abi/abi_move.c.md`, *Functions*. |
| `abi_check_move` | `src/abi/abi_move.c` | Checks a move to another storage layout: `docs/intern/abi/abi_move.c.md`, *Functions*. |
| `abi_relay_fields` | `src/abi/abi_relay_fields.c` | Matches the fields of a struct: `docs/intern/abi/abi_relay_fields.c.md`, *Functions*. |
| `abi_check_held` | `src/abi/abi_relay_held.c` | Refuses an enum or bitmask field whose type cannot carry: `docs/intern/abi/abi_relay_held.c.md`, *Functions*. 1 with a refusal. |
| `abi_relay_cells` | `src/abi/abi_relay_fields.c` | Records the runs of the elements that two fields share: `docs/intern/abi/abi_relay_fields.c.md`, *Functions*. 1 with a refusal. |
| `abi_relay` | `src/abi/abi_relay.c` | Works out how values carry over: `docs/intern/abi/abi_relay.c.md`, *Functions*. |
| `abi_check_integer` | `src/abi/abi_relay_held.c` | Compares the integers of 2 descriptions of an enum or a bitmask: `docs/intern/abi/abi_relay_held.c.md`, *Functions*. 1 with a refusal. |
| `abi_check_constants` | `src/abi/abi_relay.c` | Refuses an enum or a bitmask that kept values cannot read, with the name that the refusal gives it: `docs/intern/abi/abi_relay.c.md`, *Functions*. 1 with a refusal. |
| `abi_check_stated` | `src/abi/abi_stated.c` | Checks what a declaration states: `docs/intern/abi/abi_stated.c.md`, *Functions*. |
| `abi_check_policy` | `src/abi/abi_policy.c` | Checks the grant, the policy and the storage layout of a declaration: `docs/intern/abi/abi_policy.c.md`, *Functions*. 1 with a refusal. |
| `abi_hold_declared` | `src/abi/abi_policy.c` | Makes the module a declarer of a type that it has a slot of: `docs/intern/abi/abi_policy.c.md`, *Functions*. |
| `abi_check_on_destroy` | `src/abi/abi_on_destroy.c` | Checks the `on_destroy` that a declaration states: `docs/intern/abi/abi_on_destroy.c.md`, *Functions*. 1 with a refusal. |
| `abi_check_same_on_destroy` | `src/abi/abi_on_destroy.c` | Checks that a declaration agrees with the `on_destroy` of its type: `docs/intern/abi/abi_on_destroy.c.md`, *Functions*. 1 with a refusal. |
| `abi_check_on_clone` | `src/abi/abi_on_clone.c` | Checks the `on_clone` that a declaration states: `docs/intern/abi/abi_on_clone.c.md`, *Functions*. 1 with a refusal. |
| `abi_check_same_on_clone` | `src/abi/abi_on_clone.c` | Checks that a declaration agrees with the `on_clone` of its type: `docs/intern/abi/abi_on_clone.c.md`, *Functions*. 1 with a refusal. |
| `abi_read_layout` | `src/abi/abi_layout.c` | Reads and checks the descriptor: `docs/intern/abi/abi_layout.c.md`, *Functions*. |
| `abi_check_message` | `src/abi/abi_message.c` | Checks a message type: `docs/intern/abi/abi_message.c.md`, *Functions*. |
| `abi_check_size` | `src/abi/abi_layout.c` | Checks the stated size and alignment: `docs/intern/abi/abi_layout.c.md`, *Functions*. 1 with a refusal. |
| `abi_check_found` | `src/abi/abi_found.c` | Refuses a type that the module uses in the layout of before, in a system or in a queued change: `docs/intern/abi/abi_found.c.md`. |
| `abi_take_found` | `src/abi/abi_found.c` | Gives the slot of a found type to the type that takes its place. |
| `abi_replace_type` | `src/abi/abi_replace.c` | Decides what becomes of an earlier type: `docs/intern/abi/abi_replace.c.md`, *Functions*. |
| `abi_make_type` | `src/abi/abi_make.c` | Makes a declared type: `docs/intern/abi/abi_make.c.md`, *Functions*. |
| `abi_say_unmade` | `src/abi/abi_unmade.c` | Refuses a type that was not made: `docs/intern/abi/abi_unmade.c.md`, *Functions*. |

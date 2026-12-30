# src/storage/storage.h

This header gives what Bridge asks of storage, the part of the library that keeps the rows of every component.
Storage is internal: no module, host or backend can reach it, and the files `src/storage_*` are its one implementation.

## What is asked of it

Each function has the name of a request, as the functions of the backend seam do, and not the name of a method of storage:

- At a load, a module declares a type, and hands over the terms of its systems and observers.
- At a barrier, Bridge applies the queues and writes what each module reads.
- At an unload, Bridge drops a component that nobody declares any more.

The header does not tell how storage works a barrier: `docs/intern/storage/storage_apply.c.md`, *The steps of a barrier*, tells it.
To storage, a type is a size, an alignment and a storage layout. It also knows whether a destroy keeps it and whether a clone copies it.
`src/schema/schema.c` reads the fields of a type and the constants of an enum from its text, and Bridge keeps them outside storage.

## Storage layouts

The author of a component states its storage layout at `declare`: `docs/extern/bridge_abi.h.md`, *Storage layouts*.
Each of the 5 storage layouts has the name of what keeps the component.
These sections tell how storage keeps each layout, and a tag in each of them:

- `docs/intern/storage/storage_inside.h.md`, *A table*
- `docs/intern/storage/storage_inside.h.md`, *A sparse set*
- `docs/intern/storage/storage_bytes.h.md`, *A toggle*
- `docs/intern/storage/storage_inside.h.md`, *Direct-indexed*
- `docs/intern/storage/storage_change.h.md`, *A singleton*
- `docs/intern/storage/storage_view.h.md`, *A tag*

## Types

### bridge_world_t, module_t

The world and a loaded module. `src/inside.h` defines them.

### storage_t, storage_type_t, storage_terms_t

The storage of one world, a declared type, and the terms of one system or observer.
To the rest of the library they are opaque: `docs/intern/storage/storage_inside.h.md`, *Types*, gives their fields.

### storage_term_t

A term, as storage gets it.
Storage gets the type and the operator, and not the access: read or write is for the scheduler, and storage never uses it.

| Field | Content |
| --- | --- |
| `type` | The declared type of the term. |
| `oper` | `BRIDGE_AND`, `BRIDGE_NOT` or `BRIDGE_OPTIONAL`. |

### storage_shape_t

What `storage_declare` needs of a type: its `size` and `align`, and `kept`, its storage layout.
`lists` tells how many lists and strings it holds, and a seed finds the type by its `name`.
`declared` is the type of the world that storage keeps the values of.

### storage_list_view_t

What `storage_read_list` gives of a list beside its count: `items`, a pointer to the first item, and `room`, how many items fit there.

### storage_heard_t

The function that storage calls for an observer: one call for each change of an entity, in the order storage applies the changes.
It gets the context of the observer, the id of the entity and the events that the observer is owed.
With `BRIDGE_ON_LEAVE`, it also gets `olds`: where the value of each term lies, before the rows move, or 0. Else `olds` is null.

### single_kept_t

The value that a singleton had before a module got its settings: `docs/intern/storage/storage_single.c.md`.

| Field | Content |
| --- | --- |
| `row` | The bytes of the value. The caller gives room for the size of the type. |
| `cells` | The cells of the lists. The caller gives room for each list of the type. |
| `set` | Tells whether the singleton had a value. |

### storage_listener_t

Who gets what an observer is owed.

| Field | Content |
| --- | --- |
| `events` | The events that the observer asked for. |
| `heard` | The function that storage calls. |
| `ctx` | What storage gives to `heard` as its context. |

### storage_match_t

A match of the host while storage walks it: `docs/intern/storage/storage_match.c.md`.

| Field | Content |
| --- | --- |
| `query` | The query, which `bridge_match` checked. |
| `out` | Where the ids go, or null. |
| `max` | How many ids `out` holds. |
| `count` | How many entities passed so far. |

### storage_refs_t

The fields of references of a type, as `abi_check_refs` lists them.

| Field | Content |
| --- | --- |
| `at` | The offsets, shifted left by one. The fields that keep come last. |
| `count` | How many clear or cascade. |
| `keeps` | How many keep. |

### storage_changes_t

Where `storage_list_changes` writes the items of `bridge_read_changes`: `docs/intern/storage/storage_changes.c.md`.

| Field | Content |
| --- | --- |
| `out` | The items of the host. Or null. |
| `max` | How many items `out` holds. |
| `count` | How many items there are so far, past `max` too. |

### storage_list_t, storage_lists_t

A list field or a string of a type, as `abi_check_lists` lists them: `docs/intern/storage/storage_lists.c.md`.

| Field | Content |
| --- | --- |
| `at` | Where the head lies in the value. |
| `item` | The size of one item: 1 for a string. |
| `room` | How many items fit in the row: 0 for a string. |

A `storage_lists_t` is `at`, the entries, and `count` of them.

### storage_run_t

Bytes `from` of a value as it was, which become bytes `to` of the value as it will be.

| Field | Content |
| --- | --- |
| `from` | The offset in the old value. |
| `to` | The offset in the new value. |
| `len` | How many bytes. |

### storage_move_t

Each value of type `from` becomes a value of type `to`: zero, but for the runs that storage copies across.

| Field | Content |
| --- | --- |
| `from` | The type as it is. |
| `to` | The type as it will be. |
| `runs`, `run_count` | The runs of bytes to copy. |

### storage_usage_t

How much of three storage limits the world uses, and the most it has used.

| Field | Content |
| --- | --- |
| `entities`, `entities_peak` | The live entities, and the highest the entity index ever reached. |
| `tables`, `tables_peak` | The live tables, and the most tables ever made at one time. |
| `references`, `references_peak` | The fields of clear and cascade that the entities carry, and the most they ever carried after a barrier. |

### storage_visit_fn_t, storage_changed_fn_t

A function that storage calls for the index of an entity.
A function that storage calls with the type of a column that changed.

### enum storage_given

What `storage_give_single` did: `docs/intern/storage/storage_single.c.md`.

| Item | Meaning |
| --- | --- |
| `STORAGE_GIVEN` | The singleton has its value. |
| `STORAGE_NO_HEAP` | A list found no block. The singleton keeps the value that it had. |
| `STORAGE_NO_REFS` | `[budget] references` has no room for the fields that the singleton adds. Nothing is written. |

### enum storage_moved

How `storage_convert` or `storage_try_moves` ended.

| Value | Content |
| --- | --- |
| `STORAGE_MOVED` | Storage moved the rows. |
| `STORAGE_NO_ROOM` | Storage changed nothing: there is no room where the rows were to go. |
| `STORAGE_NO_MEMORY` | Storage changed nothing: it has no memory to hold the values while they move. |

## Constants

| Constant | Value |
| --- | --- |
| `STORAGE_HASH_MOST` | 2147483648, 2 to the power 31: the most places of the hash of tables, since `hash_room` is a power of two in 32 bits. |
| `STORAGE_PROBED` | 8, an operator past each item of `enum bridge_oper`: a term of a set that can lead. Matching reads it as optional. |

## Functions

| Function | Result |
| --- | --- |
| `storage_create` | Makes the storage of a world: `docs/intern/storage/storage_create.c.md`, *Functions*. |
| `storage_destroy` | Frees the storage of a world: `docs/intern/storage/storage_create.c.md`, *Functions*. |
| `storage_declare` | Declares a type of a `storage_shape_t`: its size, its alignment, its storage layout and how many lists it holds. `docs/intern/storage/storage_declare.c.md`, *Functions*. |
| `storage_count_free_sets` | Counts the free slots of sparse sets: `docs/intern/storage/storage_slots.c.md`, *Functions*. |
| `storage_count_free_direct` | Counts the free direct-indexed slots: `docs/intern/storage/storage_slots.c.md`, *Functions*. |
| `storage_undeclare` | Forgets a type: `docs/intern/storage/storage_slots.c.md`, *Functions*. |
| `storage_lay_terms`, `storage_take_terms` | Lay terms into a record, or into a free one: `docs/intern/storage/storage_terms.c.md`, *Functions*. |
| `storage_add_system` | Takes the terms of a system: `docs/intern/storage/storage_matched.c.md`, *Functions*. |
| `storage_add_observer` | Takes the terms of an observer: `docs/intern/storage/storage_terms.c.md`, *Functions*. |
| `storage_forget` | Forgets a record of terms: `docs/intern/storage/storage_terms.c.md`, *Functions*. |
| `storage_hear_messages` | Lets an observer hear its message type: `docs/intern/storage/storage_message.c.md`, *Functions*. |
| `storage_unhear_messages` | Stops an observer hearing its message type: `docs/intern/storage/storage_message.c.md`, *Functions*. |
| `storage_read_messages` | Copies the values of one message type for the host: `docs/intern/storage/storage_message.c.md`, *Functions*. |
| `storage_apply` | Applies the queue of each module: `docs/intern/storage/storage_apply.c.md`, *The steps of a barrier*. |
| `storage_validate_scan` | Reports to the caller every type with a changed column: `docs/intern/storage/storage_validate.c.md`, *Functions*. |
| `storage_validate_baseline` | Takes the columns as the baseline of the next check: `docs/intern/storage/storage_validate.c.md`, *Functions*. |
| `storage_validate_cells` | Checks the blocks out of the tables for `validate`: `docs/intern/storage/storage_validate_cells.c.md`, *Functions*. |
| `storage_make_writable` | Makes the set `writable` of a module: `docs/intern/storage/storage_uses.c.md`, *Functions*. |
| `storage_let_use` | Records what a module declares, and what it may write: `docs/intern/storage/storage_uses.c.md`, *Functions*. |
| `storage_end_use` | Forgets that a module declares a type: `docs/intern/storage/storage_uses.c.md`, *Functions*. |
| `storage_let_keep` | Records whether a destroy keeps a type, and whether a clone copies it: `docs/intern/storage/storage_husk.c.md`, *Functions*. |
| `storage_reserve` | Sets ids aside for a module: `docs/intern/storage/storage_ids.c.md`, *Functions*. |
| `storage_hold_runs` | Sizes the heap of the runs: `docs/intern/storage/storage_hold.c.md`, *Functions*. |
| `storage_publish` | Writes what a module reads: `docs/intern/storage/storage_publish.c.md`, *Functions*. |
| `storage_end_publish` | Forgets which tables changed: `docs/intern/storage/storage_publish.c.md`, *Functions*. |
| `storage_note_filled` | Notes whether a table holds a row: `docs/intern/storage/storage_filled.c.md`, *Functions*. |
| `storage_holds_rows` | Whether the tables of a system hold a row: `docs/intern/storage/storage_filled.c.md`, *Functions*. |
| `storage_renews` | Whether storage writes the spans or the list of a system at each barrier. |
| `storage_keep_lead` | Puts `lead_rows` back in the new terms of a system: `docs/intern/abi/abi_alloc.c.md`, *A parked system*. |
| `storage_count_table` | Writes the count of the rows on of each toggle of a table: `docs/intern/storage/storage_toggle.c.md`. |
| `storage_count_written` | Writes the count of each toggle that a system writes, in each table of its spans: `docs/intern/storage/storage_toggle.c.md`. |
| `storage_mark_written` | Marks each column that a system writes, in each table of its spans: `docs/intern/storage/storage_stamp.c.md`. |
| `storage_tick` | Adds 1 to `ticks` of the world: `docs/intern/storage/storage_age.c.md`. |
| `storage_filter_spans` | Writes in the query slot of a system the tables whose filtered columns changed: `docs/intern/storage/storage_stamp.c.md`. |
| `storage_set_toggle` | Sets the bit of a toggle row for a write of the host, and counts its column: `docs/intern/storage/storage_toggle.c.md`. |
| `storage_list_tables` | The tables that the host sees: `docs/intern/storage/storage_host.c.md`, *Functions*. |
| `storage_table_types` | Which types a table holds: `docs/intern/storage/storage_host.c.md`, *Functions*. |
| `storage_read_column` | Fills a `bridge_column_t`: `docs/intern/storage/storage_host.c.md`, *Functions*. |
| `storage_read_cells` | The cells of a type out of the tables: `docs/intern/storage/storage_host_cells.c.md`, *Functions*. |
| `storage_list_changes` | What changed at or after a tick, for the host: `docs/intern/storage/storage_changes.c.md`, *Functions*. |
| `storage_take_image` | The length of the image, and the image when it fits: `docs/intern/storage/storage_image.c.md`. |
| `storage_take_delta` | The length of a delta since a tick, and the delta when it fits: `docs/intern/storage/storage_image.c.md`. |
| `storage_sum_image` | The checksum of the sections: `docs/intern/storage/storage_image_world.c.md`. |
| `storage_apply_image` | Sets the world to the state of an image: `docs/intern/storage/storage_restore.c.md`. |
| `storage_apply_any` | Applies a full image or a delta: `docs/intern/storage/storage_delta.c.md`. |
| `storage_follow` | Notes an apply that succeeded, for the next delta: `docs/intern/storage/storage_image_world.c.md`. |
| `storage_seed_image` | Keeps the ids of the types of an image for the declares to come: `docs/intern/storage/storage_seed.c.md`. |
| `storage_read_value` | A copy of a component of an entity, with its state: `docs/intern/storage/storage_host_value.c.md`, *Functions*. |
| `storage_match` | The entities that a query of the host matches: `docs/intern/storage/storage_match.c.md`, *Functions*. |
| `storage_count_tables` | Counts the table ids: `docs/intern/storage/storage_slots.c.md`, *Functions*. |
| `storage_usage` | Tells the live and the peak entities and tables: `docs/intern/storage/storage_usage.c.md`, *Functions*. |
| `storage_is_reshaped` | Tells if the columns of a table moved: `docs/intern/storage/storage_usage.c.md`, *Functions*. |
| `storage_count_carriers` | Counts the entities that carry a type: `docs/intern/storage/storage_carriers.c.md`, *Functions*. |
| `storage_count_off` | Counts the toggled rows that are off: `docs/intern/storage/storage_values.c.md`, *Functions*. |
| `storage_visit_carriers` | Visits each entity that carries a type: `docs/intern/storage/storage_carriers.c.md`, *Functions*. |
| `storage_open_moves` | Takes the memory of the moves of a reload: `docs/intern/storage/storage_moving.c.md`, *Functions*. |
| `storage_try_moves` | Tells whether the moves have room: `docs/intern/storage/storage_moving.c.md`, *Functions*. |
| `storage_convert` | Moves components to their new types: `docs/intern/storage/storage_convert.c.md`, *Functions*. |
| `storage_close_moves` | Frees the memory of the moves: `docs/intern/storage/storage_moving.c.md`, *Functions*. |
| `storage_drop` | Drops a component that nobody declares any more: `docs/intern/storage/storage_drop.c.md`, *Functions*. |
| `storage_release` | Destroys the ids not handed out: `docs/intern/storage/storage_ids.c.md`, *Functions*. |
| `storage_count_free` | Counts the free ids of a range or of the common space, up to a limit: `docs/intern/storage/storage_free_count.c.md`. |
| `storage_mark_ids` | Notes where storage takes the next ids from: `docs/intern/storage/storage_ids_back.c.md`, *Functions*. |
| `storage_give_ids` | Undoes what `storage_reserve` took since the mark: `docs/intern/storage/storage_ids_back.c.md`, *Functions*. |
| `storage_note_ids` | Logs the ids that a refill added: `docs/intern/storage/storage_id_log.c.md`, *Functions*. |
| `storage_ids_tail` | Gives the tail of a spawn block that a delta holds: `docs/intern/storage/storage_id_log.c.md`, *Functions*. |
| `storage_make_refs` | Makes the index of references: `docs/intern/storage/storage_refs.c.md`, *Functions*. |
| `storage_drop_refs` | Frees it: `docs/intern/storage/storage_refs.c.md`, *Functions*. |
| `storage_set_refs` | Gives a type its list of references: `docs/intern/storage/storage_holders.c.md`, *Functions*. |
| `storage_set_lists` | Gives a type its list fields: `docs/intern/storage/storage_lists.c.md`, *Functions*. |
| `storage_find_list` | Finds the list field of a type at an offset: `docs/intern/storage/storage_lists.c.md`, *Functions*. |
| `storage_take_list_cells` | Takes the cells of a type at its declaration: `docs/intern/storage/storage_list_cells.c.md`, *The cells*. |
| `storage_put_record` | Writes what the block of the cells says about the fields: `docs/intern/storage/storage_list_cells.c.md`. |
| `storage_read_list` | Answers `bridge_read_list`: `docs/intern/storage/storage_list_read.c.md`. It fills a `storage_list_view_t`: `items` and `room`. |
| `storage_forget_fields` | Frees the references and lists of a type that goes: `docs/intern/storage/storage_lists.c.md`, *Functions*. |
| `storage_room_refs` | Counts the room of references at a barrier: `docs/intern/storage/storage_refs.c.md`, *Functions*. |
| `storage_fold_clone` | Folds a clone change: `docs/intern/storage/storage_clone_fold.c.md`, *Functions*. |
| `storage_place_clones` | Places the copies of each clone change: `docs/intern/storage/storage_clone_fold.c.md`, *Functions*. |
| `storage_settle_refs` | Brings the index up to date after a fold: `docs/intern/storage/storage_ref_settle.c.md`, *Functions*. |
| `storage_doom` | Destroys the holders that a cascade dooms: `docs/intern/storage/storage_refs.c.md`, *Functions*. |
| `storage_seek_left` | Lets the next barrier look at each entity: `docs/intern/storage/storage_ref_again.c.md`, *Functions*. |
| `storage_has_type` | Whether the entity of an id lives and carries a type: `docs/intern/storage/storage_holders.c.md`, *Functions*. |
| `storage_holds_refs` | The count of references that clear or cascade in a type: `docs/intern/storage/storage_holders.c.md`, *Functions*. |
| `storage_add_ref` | Adds an entry of the index: `docs/intern/storage/storage_ref_index.c.md`, *Functions*. |
| `storage_forget_ref` | Frees an entry: `docs/intern/storage/storage_ref_index.c.md`, *Functions*. |
| `storage_list_holders` | Lists the holders of a target: `docs/intern/storage/storage_holders.c.md`, *Functions*. |
| `storage_mend_refs` | Mends the index after a step with no fold: `docs/intern/storage/storage_ref_mend.c.md`, *Functions*. |
| `storage_hand_out` | Ends the hold on a list of ids: `docs/intern/storage/storage_held.c.md`, *The ids that a block holds*. |
| `storage_give_single` | Gives a singleton its value, or tells why it cannot: `docs/intern/storage/storage_single.c.md`, *Functions*. |

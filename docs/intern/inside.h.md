# src/inside.h

This header gives the inside of the library: what a world, a module, a system and a declared type are.
Nothing here crosses a seam.

The header includes `include/bridge.h`, `include/bridge_abi.h`, `include/bridge_backend.h`, `src/region/heap.h`, `os.h` of mosl, `src/pool/pool.h`, `src/region/region.h`, `src/schema/schema.h` and `src/storage/storage.h` first.
After its types, it includes the headers that use them: `src/say/say.h`, `src/schedule/schedule.h`, `src/bridge/bridge_inside.h`, `src/block/block.h` and `src/abi/abi.h`.

## Nothing is allocated in a phase

A phase and the barriers after it never call the allocator.
Each thing that they use got its room when the world was made or when a module loaded, from a number that somebody stated:

| What | When | How much |
| --- | --- | --- |
| The rows, tables and indexes of storage | At create | From `[budget]`. |
| What a dispatch works in | At create | `[budget] systems` long. |
| What a schedule is made in | At create | `[budget] systems` squared, in bits. |
| The block of ids of a module | At load | `spawns` long. |
| The queue of changes of a module | At load | `changes` bytes. |
| The slots of a module, for the types that it declares or finds | At load | `[budget] types` and 1 more: `docs/intern/abi/abi_find.c.md`. |
| The list of who triggered an observer | At load | As many records as the `spans` of the module can publish. |
| The marks that order the queues | When a module gets a system, and before a lifecycle call | One for each system of the module. |
| The heap that orders the runs of a barrier | At create | `[budget] modules` long. |
| The record of the blocks of `[budget] heap` | At create | One block for each 16 bytes of the heap. |
| The batch of messages | At create | `[budget] messages` bytes: `docs/intern/storage/storage_message.c.md`. |

A load, a reload and an unload of a module allocate, and so do the creation and the destruction of a world.
They allocate the record of the module, of each of its systems and of each of its types, and the rooms above.
None of them is on the hot path.

## Types

| Type | Content |
| --- | --- |
| `open_backend_t` | A backend that the deployment configured, opened. |
| `declared_type_t` | A component or another declared type, by its namespaced name. |
| `pending_t` | Who triggered an observer since the last barrier, and how: `id` and `events`. |
| `system_term_t` | What the conflict graph reads of a term. `touches` is the component, or null where it reads nothing. `writes` is false for `BRIDGE_NOT`, and `filters` true for `BRIDGE_CHANGED`. `stated` is the operator as the module stated it, for `bridge_system_terms`. A target term keeps the term it `follows` and its `field`, and `touches` nothing for `BRIDGE_TARGET_NOT`. `size` is the size of its type. |
| `say_gap_t` | The gap of the records of one failure: `docs/intern/say/say_gap.c.md`. `at` is when its last record went, and `said` is whether one went. `held` counts the records held back since, and `sum` adds their numbers of changes. |
| `system_use_t` | One use of a component by a system in the index: its system `s`, its `type`, and the `next` use of the type. |
| `bridge_system_t` | A system or an observer. |
| `module_mark_t` | Where the changes of one turn begin in the queue of a module: `turn` and `at`. |
| `module_t` | A loaded module. |
| `change_t` | One queued change. |
| `schedule_matrix_t` | Who runs before whom among `n` systems or names. |
| `schedule_pairs_t` | The names of the pairs of `[order]`, and their closed matrix. |
| `bridge_world_t` | A world. |

### An open backend

| Field | Content |
| --- | --- |
| `name` | The name of the backend in the deployment. |
| `path` | The path of its library in the deployment, which `close_backends` pins. |
| `lib` | Its library, opened. |
| `api` | Its entries, found by name. |
| `be` | The backend, started with its settings. |
| `capabilities` | What the backend states that it can do. |
| `shared` | The shared block, as this backend sees it. |
| `reservation`, `guard`, `granule` | The address space that the backend needs around a block it maps: `docs/intern/block/block_create.c.md`, *The shape of a block*. |

### A declared type

Storage holds the rows of a component, and this record is what a load checks.

| Field | Content |
| --- | --- |
| `name` | The namespaced name. |
| `type` | The type as storage knows it: a size. |
| `s` | Its fields or its constants, read from its text. |
| `kind` | What it is: a struct, an enum, a bitmask or a tag. |
| `storage` | The storage layout that each declarer stated. |
| `on_destroy` | What a destroy does to it, an item of `enum bridge_on_destroy` that each declarer states: `docs/intern/abi/abi_on_destroy.c.md`, *One on_destroy for each type*. |
| `on_clone` | Whether `clone` copies it, an item of `enum bridge_on_clone` that each declarer states: `docs/intern/abi/abi_on_clone.c.md`, *One on_clone for each type*. |
| `size`, `align` | Its size and its alignment. |
| `fingerprint` | The fingerprint of its descriptor, which names its layout in a record: `docs/intern/abi/abi_stated.c.md`, *The fingerprint*. |
| `desc`, `desc_len` | A copy of its descriptor, which a later declaration is compared with: `docs/intern/abi/abi_layout.c.md`, *One layout*. |
| `declarers` | How many loaded modules declared it. |
| `users` | How many components name it as the type of a field, and how many modules found it. It is atomic: `docs/intern/abi/abi_find.c.md`, *The room of the slots*. |
| `deps`, `dep_count` | The declared types that its own fields name. |
| `zero` | `size` bytes of zero: what an attach with no value copies. |
| `replaces` | At a reload, the type of this name whose rows become the rows of this type when the reload holds. |
| `superseded` | That another type of this name will take the place of this type. |
| `level` | How many fields are between this type and the one of a look through the fields: `docs/intern/abi/abi_moved.c.md` and `docs/intern/reload/reload_lead.c.md`. |
| `runs`, `run_count` | On the type that is superseded, which bytes of its value are which bytes of the value of its successor. |
| `lost` | On that type, the text of what its values lose and the config does not accept, or null: `docs/intern/abi/abi_move.c.md`, *The rows that count*. |
| `uses` | The first use of it by a system, or `nullptr`: `docs/intern/schedule/schedule_uses.c.md`, *The index*. |
| `lists`, `list_count` | Its list fields and strings, as storage keeps them: `docs/intern/storage/storage_lists.c.md`. |

`runs` is null if the bytes are the same: `docs/intern/abi/abi_relay_run.c.md`, *A run*.

### A loss that a reload accepts

`module_loss_t` tells what 1 name of `losses` costs.

| Field | Content |
| --- | --- |
| `rows` | How many rows lose something under that name, plus one. 0 if none did when the type was declared. |
| `type` | The type that is superseded, or null if no type loses that name. |

### A system

A system and an observer are a query and a function either way, so one record serves both.

| Field | Content |
| --- | --- |
| `m` | Its module. |
| `name` | The name that it registered. |
| `full` | How `[order]` names it: the stem of its module, a colon, then its name. |
| `full_len` | How many bytes `full` has, so the trace counts them once. |
| `named` | The index of `full` among the names of `[order]`: `docs/intern/schedule/schedule_names.c.md`, *The index of a system*. |
| `phase` | Its phase, or the barrier for an observer: `docs/intern/abi/abi_system.c.md`, *observe*. |
| `matched` | Its terms, as storage holds them. Null with no terms. |
| `asked` | What it asked storage for, kept to put a system back as it was after a reload took it out of storage. |
| `events` | The events that an observer asks for. |
| `terms` | How many terms it has. |
| `fn` | Its function. |
| `level` | Its level in its phase: a level runs before the next. |
| `job` | The index of its job in `run_jobs` of the world: `docs/intern/schedule/schedule_commit.c.md`, *The jobs*. |
| `fresh`, `dirty` | The marks that the next build looks at: `docs/intern/schedule/schedule_marks.c.md`, *The marks*. |
| `at` | Its place in `systems` of the world at the last build. |
| `grouped` | The stamp of the last group that held it: `docs/intern/schedule/schedule_group.c.md`, *The steps*. |
| `parked` | Whether a reload parked it: `docs/intern/abi/abi_alloc.c.md`, *A parked system*. |
| `led` | `storage_holds_rows` of the system at the time that a reload parked it. |
| `off` | Whether a host turned it off: `docs/intern/bridge/bridge_switch.c.md`. |
| `observer` | Whether it is an observer. |
| `skips_idle` | Whether the system stated `BRIDGE_IDLE_SKIP`: it runs only when its tables hold a row. |
| `exclusive` | Whether the system stated `BRIDGE_RUN_EXCLUSIVE`: it runs alone, between two barriers. |
| `applied` | Whether a change of an exclusive system applied in its last call: `docs/intern/storage/storage_written.h.md`. |
| `pinned` | Whether the system stated `BRIDGE_RUN_PINNED`: its job runs on the thread of the caller. |
| `filters` | Whether a term of the system is `BRIDGE_CHANGED`, so its query slot is filtered before each run. |
| `ran` | Whether the system ran once since it was made. |
| `called` | Whether the last job of the system called it. |
| `seen` | `ticks` of the world at its last run: `docs/intern/storage/storage_stamp.c.md`, *The match*. |
| `pending`, `pending_count`, `pending_room` | Who triggered it since the last barrier, how many, and the room of the list. |
| `removed`, `removed_size` | The record of removed values of each pending trigger, and the bytes of one: `docs/intern/abi/abi_removed.c.md`. |
| `next_triggered` | The next observer of the list `triggered` of the world: `docs/intern/schedule/schedule_triggered.c.md`, *The list*. |
| `place` | Its place in its phase, from 0, at its dispatch: `docs/intern/schedule/schedule_jobs.c.md`, *The turn of a system*. |
| `span_at`, `span_room` | Where storage last wrote its spans in the span region, and how many spans that place holds: `docs/intern/storage/storage_spans.c.md`. |
| `shown` | How many ids of the list of `matched` its query slot had room for at the last publish. `matched` is what the query matches, and `shown` is what the module sees of it. Only `put_spans` writes it, and only `storage_filter_spans` reads it. |
| `turn` | Where it comes among all that ran before the barrier. |
| `failed`, `why` | How its dispatch ended, said after the join. |
| `ended` | Whether its dispatch gave `BRIDGE_END`, noted after the join. |
| `again` | Whether its dispatch gave `BRIDGE_AGAIN`, noted after the join. |
| `failures` | Its own count of failures. |
| `gap` | The gap of the records of its failures: `say_gap_t`. |
| `changes`, `change_count` | The components that it stated that it attaches or detaches. They lie after the terms, in the same block. |
| `slot` | Its slot among the systems of its module, or among its observers: what `add_system` or `observe` gave. |
| `stated_before` | The order that its module states, as bits: `docs/intern/schedule/schedule_before.c.md`, *The bits*. They lie after the changes, in the same block. |
| `use`, `use_count` | Its uses of components in the index: `docs/intern/schedule/schedule_uses.c.md`, *The index*. They lie after the bits of `stated_before`, in the same block. |
| `calls`, `nanos` | The profile: how many times it ran, and the nanoseconds it spent, both since its load. Written only while `profile` is on. |
| `term` | Its `terms` terms, as the conflict graph reads them. |

### A module

| Field | Content |
| --- | --- |
| `w` | The world. |
| `identity`, `ns`, `stem` | Its identity, its namespace, and its identity without the version. |
| `on`, `image`, `instance` | Its backend, its loaded image and its instance. |
| `memory` | Its private block, as its backend sees it. |
| `priv`, `priv_reserve` | The private block, and the address space reserved for it. |
| `scratch`, `scratch_len` | Where the scratch arena is, and its length. |
| `ring`, `ring_len`, `ring_tail` | The start of the log ring, how many records it holds, and how many records were drained. |
| `spans`, `spans_len` | The span region: the query slots, the lists of the observers, `column_base` and the spans. |
| `access_at` | Where the rows of access of its systems and observers begin, in its private memory: `docs/intern/storage/storage_access.c.md`. |
| `had_triggers`, `spans_end` | What storage last wrote in the span region: that the list of an observer was not empty, and where the spans end. |
| `spans_peak` | The high-water of the span region at a barrier, which `bridge_module_usage` reports. A new instance starts at 0. |
| `declared`, `policy`, `may_write`, `declared_count` | By slot: the component, what the module stated for unload, and whether its grants let it write the component. |
| `asked_count` | How many types `find` asked for in a phase, after the slots, until the next barrier holds them: `docs/intern/abi/abi_find.c.md`. |
| `found_count` | How many of the last slots a barrier made of such types. The slots before them come from `init` or `reload`. |
| `systems`, `system_count`, `observers`, `observer_count` | Its systems and its observers, by slot. |
| `work_limit` | The work limit set before each dispatch. |
| `ids`, `id_count`, `id_next`, `id_room` | The ids that it may hand out, taken from storage at a barrier: the block, how many, the next, and the room. |
| `ids_log` | The log of the ids that each refill added, for the tail of a delta: `docs/intern/storage/storage_id_log.c.md`. |
| `id_mark` | Where storage took its first ids from, for a load or a reload that fails: `docs/intern/storage/storage_ids_back.c.md`. |
| `ids_short` | That the entity ceiling cut its last refill short. |
| `spawns`, `persistent` | What its config states for `spawns` and `persistent`. |
| `arena_at`, `arena_left`, `arena_share` | Its share of the persistent arena: where `alloc` takes next, what is left of the range, and the size of the share. |
| `owned`, `own_count`, `own_next`, `own_room` | The ranges of the arena that are its share, how many, the next that `alloc` moves to, and the room of the list. |
| `queue`, `queue_len`, `queue_room` | What it asked to change, applied at the next barrier in the order it asked, and the bytes used and stated. |
| `read`, `write`, `read_count`, `write_count` | Its grants. |
| `phase_from`, `phase_to`, `phase_names` | The phases that it names and the deployment calls otherwise, and which phase of the deployment each is. |
| `pinned`, `thread` | Whether it is pinned, and the thread that loaded it. |
| `pins` | How many of its systems stated `BRIDGE_RUN_PINNED`. Above 0, the module holds the host to its thread, as `pinned` does. |
| `hot_reload`, `on_error` | What its config states for them. |
| `shutdown`, `shutdown_timeout` | Its export `shutdown`, and the timeout of that call. |
| `max_failures`, `failures` | The `max_system_failures` of its config, and the count of the failures that are no system's. |
| `changed_now`, `fault_now` | At this barrier, or at an apply since the last one: it changed an entity, and the words of its fault, or null. |
| `reached` | The system whose count reached the number, if one did. |
| `left` | How many of its changes this barrier did not apply, by cause: no table, no columns, no references, no heap, or no batch room. |
| `gaps` | One gap for each kind of barrier fault of the module. Items 0 to 4 are for the causes of `left`, and 5 for the barred destroys. Item 6 is for the attaches to ids never handed, and 7 for the edits that changed nothing. |
| `writable` | 2 sets of types, as storage numbers them: the types that it may write, then the types that it declares. |
| `barred` | How many entities it asked to destroy at this barrier that carry none of those types. |
| `unhanded` | The count of the held-id attaches and detaches it asked this barrier. |
| `skipped` | How many of its attaches, detaches, resizes and destroys changed nothing: their entity was dead, or a husk. Each barrier says the count and sets it to 0, but not for the module that `bridge_write` writes as. |
| `list_from` | Where the list of the last `bridge_write` begins in its queue. A change before it does not count in `skipped`. Each barrier sets it to 0 when it empties the queue. |
| `config` | The component that its settings seeded. |
| `in_init`, `stopped` | It is in its first call, and it is stopped. |
| `ending` | It is in its `shutdown`, so it gets no slot any more. |
| `unseen` | Its load or its reload failed after its first call. So no barrier saw it, and its view is that of a world with no entity. |
| `deaf` | It is the new instance of a reload while an old one ends, so its observers hear nothing. |
| `running`, `turn` | What runs in it now, or null for a lifecycle call, and the turn of that call. |
| `marks`, `mark_count`, `mark_room`, `mark_at` | Where the changes of each turn begin in its queue, and the next mark that the barrier takes. |
| `reloads` | The instance that this one is to take the place of. |
| `anew` | The new instance that takes the place of this one in a group reload, once it started. |
| `regrouping` | That a group reload is replacing this old instance, so the declare of another member of the group passes over it. |
| `lender` | The new record, during the `shutdown` of this old instance in a reload: `spawn` and `alloc` take from it. Else null. |
| `lent` | How many ids the new record had taken when that `shutdown` began. |
| `range` | The sorted place of the range that its block fills from, plus 1. 0 is the common space. |
| `losses`, `loss_count` | What a reload accepts to lose. |
| `loss_rows` | By loss, a `module_loss_t`. |
| `refused`, `why` | An entry refused during the call in progress, and why. |
| `next` | The next loaded module. |
| `next_work`, `working` | The next module of the work list, and whether the module is on it: `docs/intern/block/block_work.c.md`. |
| `linked` | Whether the world lists the module among its modules. |
| `renewed` | How many of its systems storage writes at each barrier: those that pick their lead, and those that list ids. |
| `place` | Its rank among the modules: `docs/intern/block/block_sort.c.md`. |

The library keeps here each offset that it acts on, and never reads the offset back from the header.
`docs/intern/block/block_log_line.c.md`, *A line handed to the sink*, tells why.
`declared`, `policy` and `may_write` are found once, at `declare`, and each attach reads them.

Only the thread of the module touches what is set aside for it alone: its ids, its share of the arena and its queue.
Each system has its own count of failures, and `failures` counts what is no system's.
A barrier that could not place an entity that the module changed raises it, and a barrier that placed all it changed lowers it.

With `marks`, the barrier can apply the queues in order: `docs/intern/storage/storage_runs.h.md`, *The order of the queues*.

A reload can give the share one more range: `docs/intern/reload/reload_share.c.md`, *A share that a reload grows*.
`alloc` moves to the next range as `docs/intern/abi/abi_alloc.c.md`, *The persistent arena*, tells.
At unload, the ranges go back to the arena: `docs/intern/module/module_share.c.md`, *When a share goes back*.

### A queued change

`change_t` is one change in the queue of a module: `id`, the component `c`, the `size` of the value, and the operation `op`.
`size` bytes of value follow it, padded to a multiple of eight. For a type with lists, `size` also counts the items after the value.
A change is `BRIDGE_CHANGE_HEAD` bytes of `include/bridge_abi.h`, 24, and a `static_assert` checks it.
`BRIDGE_CHANGE_BYTES` gives the bytes of a change with its value, and each step of the queue uses it.
The fold of a barrier can write `CHANGE_SKIPPED` into `op`: `docs/intern/storage/storage_change.h.md`, *The fold*.

### A matrix of reach

Bit `j` of row `i` of a `schedule_matrix_t` says that `i` runs before `j`.

| Field | Content |
| --- | --- |
| `bits` | The rows, one after the other. |
| `n` | How many systems or names. |
| `words` | How many 64-bit words a row has: `(n + 63) / 64`. |

### The pairs of a world

A `schedule_pairs_t` holds the pairs of `[order]`: `docs/intern/schedule/schedule_order.c.md`.

| Field | Content |
| --- | --- |
| `names` | Each name of a pair, copied, in the order met. |
| `n` | How many names. |
| `pairs` | The two names of each pair, by index into `names`: a load reads them to refuse a pair of two phases. |
| `pair_count` | How many pairs. |
| `reach` | Who runs before whom among the names, closed at create: `docs/intern/schedule/schedule_order.c.md`, *The pairs*. |

### A world

| Field | Content |
| --- | --- |
| `sink`, `ud` | The sink of the host, and what it is handed with each record. |
| `caller` | The id of the thread whose call of the world runs, or 0: `docs/intern/bridge/bridge_check.c.md`, *A call from another thread*. |
| `backends`, `backend_count` | The backends of the deployment, opened. |
| `reservation`, `guard`, `granule` | The shape of the shared block: the largest that any backend stated. Each block is allocated with this address space. |
| `stopped_by`, `stopped_stem` | Why nothing runs any more, and the stem of the module whose return lifts the stop. Null while the world runs. |
| `stopped_why`, `stopped_name` | The two arrays that `stopped_by` and `stopped_stem` point at. |
| `phases`, `phase_count` | The phases of the deployment, by name. |
| `barriers` | The count of barriers that ran. |
| `ticks` | The tick of the marks of changes. A level, a barrier or a toggle by the host adds 1: `docs/intern/storage/storage_stamp.c.md`. |
| `end_asked` | Whether a system or an observer gave `BRIDGE_END` since the last phase that ran. |
| `again_asked` | Whether a system of the phase that runs gave `BRIDGE_AGAIN`. |
| `turns` | How many lifecycle calls ran since the last barrier. |
| `parked` | The systems out of storage while their module reloads. |
| `arena_ranges` | How many ranges of the arena the modules hold. |
| `run_jobs`, `run_handed`, `run_lists`, `run_callers` | The jobs of the last build, and what the dispatch of a phase works in, `[budget] systems` long. |
| `job_count` | How many jobs `run_jobs` holds. |
| `triggered` | The first observer that something triggered since the last barrier, or `nullptr`. |
| `build_in`, `build_bits` | What the schedule is made in, when a module comes or goes. |
| `build_stamp` | The stamp of the last group of a build: `docs/intern/schedule/schedule_group.c.md`, *The steps*. |
| `order` | The names of the pairs of `[order]`, and their closed matrix. |
| `pool` | The threads that run a phase. |
| `shared`, `shared_len`, `shared_reserve` | The shared block, its length, and the address space reserved for it. |
| `index`, `entities` | The entity index in the shared block, and `[budget] entities`. |
| `ranges`, `range_place`, `range_count` | The ranges of ids, sorted by their first index, and the sorted place of each range of the config: `docs/intern/bridge/bridge_ranges.c.md`. |
| `arena`, `arena_len` | Where the persistent arena begins, and its length. |
| `columns`, `columns_len` | Where the column region begins, and its length. |
| `heap`, `heap_at`, `heap_len` | The heap of the lists and strings, where it begins, and its length: `docs/intern/region/heap.h.md`. |
| `messages`, `messages_len`, `message_used`, `message_peak` | The batch of messages, its length, the end of its last record, and the high-water of that end. |
| `messages_fresh` | Set by a call of the host. The next barrier empties the batch: `docs/intern/storage/storage_message.c.md`. |
| `sparse_sets`, `sparse` | `[budget] sparse_sets`, and where their indexes begin: one after another, each a `u32` for each entity there may be. |
| `direct_indexed`, `direct` | `[budget] direct_indexed`, and where their bits begin: one after another, each a bit for each entity there may be. |
| `directory` | Where the table directory begins: `docs/intern/block/block_layout.c.md`. |
| `arena_space`, `column_space` | What of the arena and of the column region is handed out. |
| `layout_moved` | Set when a module comes or goes, or when a declaration changes. |
| `tables` | `[budget] tables`: how many tables may exist at one time. |
| `max_types`, `max_systems`, `max_terms` | `[budget] types`, `systems` and `terms`. |
| `references` | `[budget] references`, or 0 for `BRIDGE_NONE`. |
| `storage` | What keeps the rows: `src/storage/storage.h`. |
| `types`, `type_count` | The declared types. |
| `listed`, `listed_count` | The declared types that a reload did not replace, sorted by name: the list of `describe`. It is the second half of the block of `types`: `docs/intern/abi/abi_listed.c.md`. |
| `systems`, `system_count` | The systems of every module, in the order of registration: `docs/intern/abi/abi_subscribe.c.md`, *The slot*. |
| `modules`, `module_count`, `max_modules` | The loaded modules, how many, and `[budget] modules`. |
| `work`, `work_mixed` | The head of the work list, and whether the list needs a sort: `docs/intern/block/block_work.c.md`. |
| `work_told` | Whether the work list comes from an image, and no barrier checked it yet: `docs/intern/block/block_apply.c.md`, *The first apply after an image*. |
| `writer` | The module of the `bridge_write` that runs its barrier now, else null. The barrier does not tell its skipped edits: `docs/intern/storage/storage_settle_say.h.md`. |
| `places` | The place that the next loaded module gets. |
| `profile` | Whether a phase times each system and observer: true when `profile` of the config is `BRIDGE_TRUE`. `docs/intern/schedule/schedule_dispatch.c.md`, *The time*. |
| `validate` | Whether a phase checks each column for a write no system declared: true when `validate` of the config is `BRIDGE_TRUE`. `docs/intern/schedule/schedule_dispatch.c.md`, *The check*. |
| `track_changes` | Whether storage marks the columns that change: true when `track_changes` of the config is `BRIDGE_TRUE`. |
| `trace`, `trace_ud` | The function that hears each run and each barrier, and its `ud`: what `bridge_set_trace` set. Null while no host listens. |
| `observer_passes` | From the deployment: how many barriers a call can run: `docs/intern/block/block_barrier.c.md`, *Passes*. |
| `failure_gap` | The value of `failure_gap` of the config, in ms, or `BRIDGE_NONE`: `docs/intern/say/say_gap.c.md`. |
| `table_growth`, `table_hash_fill`, `table_retry`, `table_keep` | The four keys of the deployment that tune storage: `docs/intern/storage/storage_grow.h.md`, *Growth*, `docs/intern/storage/storage_made.c.md`, *The hash of tables*, `docs/intern/storage/storage_room.h.md`, *Running out*, and `docs/intern/storage/storage_keep.h.md`. |

A world is stopped at a barrier, where nothing is allocated.
So `stopped_by` and `stopped_stem` point at the two arrays after them.
The list of gaps of the arena has room for one gap more than `arena_ranges`, made when a range is taken.
So a range given back never asks for memory.
`docs/intern/schedule/schedule.h.md`, *Cost*, tells why a load, a reload and an unload cannot fail for the room of the schedule.

`docs/intern/block/block_layout.c.md`, *The parts*, gives the parts of the shared block, and where each begins.

## Constants

| Constant | Value |
| --- | --- |
| `CHANGE_DESTROY` | 1: a queued `destroy`. |
| `CHANGE_ATTACH` | 2: a queued `attach`. |
| `CHANGE_DETACH` | 3: a queued `detach`. |
| `CHANGE_CLONE` | 4: a queued `clone`. |
| `CHANGE_RESIZE` | 5: a queued `resize`: `docs/intern/storage/storage_list_resize.c.md`. |
| `CHANGE_SEND` | 6: a queued `send`: `docs/intern/storage/storage_message.c.md`. |
| `CHANGE_SKIPPED` | 7: a queued attach or destroy of a husk, which the fold did not apply. The barrier writes no value of it. |
| `TURN_LIFECYCLE` | `1 << 32`: the turns of the lifecycle calls. |
| `TURN_SYSTEM` | `2 << 32`: the turns of the systems of a phase. |
| `NAME_MOST` | 127: the longest name, in bytes, that a declared type, a system or an observer can have. The longest identity of a module is `BRIDGE_IDENTITY_MOST` of `include/bridge.h`. |

A turn orders all the calls that ran before a barrier.
The observers of the last barrier come first, then the lifecycle calls, then the systems of the phase, each in the order it ran.
The low 32 bits of a turn give that order.

## Functions

| Function | Source | Result |
| --- | --- | --- |
| `module_discard` | `src/module/module_discard.c` | Frees a module: `docs/intern/module/module_discard.c.md`, *Functions*. |
| `module_shut_down` | `src/module/module_shutdown.c` | Runs the `shutdown` of a module: `docs/intern/module/module_shutdown.c.md`, *Functions*. |
| `module_free_type` | `src/module/module_free_type.c` | Frees a declared type: `docs/intern/module/module_free_type.c.md`, *Functions*. |

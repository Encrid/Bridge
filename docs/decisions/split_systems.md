# The split systems

The question: how does one system walk its rows on several threads at once, with the same results as on one?
State: decided on 2026-12-13, by `docs/contributing/needs.md`: *8. Conclusion*.
The owner approved item T1 of the coverage list: one system on several threads, opt-in, with one Wasm instance for each worker.

## 0. Where it sits

The pool of a world runs the systems of one level at once, but each system runs in one call on one thread.
A system with most of the rows of a frame, as a move over each body, keeps one core busy while the others wait.
Each project on Bridge with one heavy system meets this, and a game of many bodies has one.
A module cannot split the work itself: a Wasm module makes no thread, and an instance takes one call at a time.
A solution runs one system as several calls, each over its own part of each table, and merges their changes in a stated order.

## 1. The problem

- An instance is the unit that runs, and only one thread calls it at any moment.
- Each system and observer of a module takes its turn on the one instance of that module.
- The private memory of an instance holds its header, scratch arena, log ring, spans and the queue state of its calls.
- `spawn` takes ids from one block of the module, so two calls at once would race on it.
- The barrier applies queued changes by call order, and that order must not depend on the threads.
- A native module of BB-Native keeps the api of its first instance in a global, and fails a call from another.
- A module walks each span from row 0 to the row count, and knows no part of a table.
- A backend refuses each header size that it does not know. A released backend knows 148 bytes only.
- `init` sets the own memory of an instance: its globals and its static data. A new instance has none of it.

## 2. What is written

```text
docs/extern/bridge_backend.h.md, *Instances*
  "An instance is of the backend of its image. Bridge calls an instance from one thread at a time."
docs/extern/bridge_backend.h.md, *backend_capability*
  "BACKEND_SIDE_BY_SIDE | Two instances of one module can exist at one time."
docs/extern/bridge.h.md, *bridge_run_phase*
  "The systems and the observers of one module run one after another, and each one from its start to its return."
docs/extern/bridge_abi.h.md, *The size of the header*
  "A backend refuses an unknown size with one line"
docs/extern/bridge_abi.h.md, *The state of a module*
  "A module keeps its state in the world: in components, singletons and its share of the persistent arena."
docs/contributing/needs.md, *Deterministic*
  "No result depends on the time, on the order of the threads or on an address of memory."
```

## 3. References

Each source below comes from the reports in `D:/Work/m42/research`, read on 2026-12-13.

| Reference | What it does |
| --- | --- |
| flecs, `multi_threaded` systems: `research/scratch_flecs/docs/Systems.md:1682-1690` | The scheduler runs the system on each worker. It cuts each table into N contiguous slices, where N is the count of threads. |
| flecs, `ecs_worker_iter`: `research/scratch_flecs/src/iter.c:1012-1050` | A worker of index i of N walks slice i of each table. The same entity stays on the same thread until the next sync point. |
| Bevy, `Query::par_iter`: `research/scratch/bevy/crates/bevy_ecs/src/query/par_iter.rs:15-76` | One task for each batch. Small storages group into one batch, and large ones split into ranges. |
| Bevy, `BatchingStrategy`: `research/scratch/bevy/crates/bevy_ecs/src/batching.rs:24-34` | It sets the limits of a batch and the batches for each thread. |
| Unity Entities, `IJobChunk.ScheduleParallel`: `research/src/unity_entities/entities/package/Unity.Entities/IJobChunk.cs:175,327-332` | One job for each chunk of at most 128 entities, on the workers of the job system. |
| Unity Entities, playback of a parallel command buffer: `research/src/unity_entities/entities/package/Documentation~/systems-entity-command-buffer-playback.md:3-14` | The order of recording depends on the jobs. A sort key that does not depend on them makes the playback deterministic. |
| Mass, `FMassEntityQuery::ParallelForEachEntityChunk`, `SetParallelCommandBufferEnabled`: `research/mass_scratch/api_API_Runtime_MassEntity_FMassEntityQuery_5.7.txt:131,444-456`, from https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/MassEntity/FMassEntityQuery?application_version=5.7 | One job for each chunk, and one command buffer for each job, merged after the jobs. |

What the references teach:

- Each of them splits the rows of one system, by chunk, by batch or by slice of each table.
- flecs cuts each table into one slice for each worker, so no slice waits on a queue.
- Each change from a part goes to a buffer of that part. Unity sorts by a key, so the playback does not depend on the jobs.
- Bevy and Unity hand out batches to free threads. Thus the part that a thread runs depends on the timing.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. The current state: one call, and the split is the business of the module | No new seam. | A Wasm module makes no thread. A native one would run its threads outside the pool and the order. | One core for the heaviest system. |
| B. Bridge cuts each table into `split` slices. An instance of the module for each slice walks it, and the barrier applies the changes in slice order | The part of each call is fixed by the setting. Each instance has its own ids, scratch and queue. | A copy of the span region for each extra instance. A tiny table gives tiny slices. | One system on `split` threads, with one result for each value of `split`. |
| C. Batches of a stated row count, handed to free instances as Bevy and Unity do | A balance that follows the time of each batch. | The instance that runs a batch depends on the timing, and so do the ids that `spawn` gives. | A result that depends on the threads, unless ids get a scheme for each batch. |
| D. B, with whole tables as the parts | No row bounds to learn. | One large table runs on one thread, the case that matters. | No gain for a world of one big table. |
| E. A thread of the module inside one call | The module splits as it wants. | Wasm has no threads here. The calls of an instance stop being one at a time. | A native-only feature, outside the pool and the order. |

## 5. Overlap

- The pool already runs the jobs of a level, and joins them before the next level.
- `BACKEND_SIDE_BY_SIDE` already lets two instances of one module exist, for a reload.
- A barrier already writes the span region of each module whose views changed.
- The queue, the log ring, the spawn block and the scratch arena are already state of one instance.
- `run` of the statement already takes an item for how a system runs. A split is one more item.
- `size` of the header already tells a backend and a module which fields exist.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | No: one core | Yes: `split` cores, and a copy of the spans only when they change | Yes | Partly | Partly |
| Scalable | No | Yes: each slice grows with its share of the rows | Yes | No: one table on one core | Partly |
| Future-proof | No | Yes | Partly: an id scheme to add later | Partly | No |
| Modular | Yes | Yes: a module opts in, and others do not see it | Yes | Yes | No: the module owns threads |
| Composable | Yes | Yes: the slices of one system write disjoint rows | Yes | Yes | No |
| Extensible | Partly | Yes | Yes | Partly | Partly |
| Minimal | Yes | Yes: one item of `run`, one config field, two header fields, and one field in each of two host rows | No: a batch size, a queue and an id scheme | Yes | No |
| Explicit | Yes | Yes: the slice and the count are in the header | Partly | Yes | No |
| Portable | Yes | Yes: each backend with `BACKEND_SIDE_BY_SIDE` | Yes | Yes | No: no threads in Wasm |
| Deterministic | Yes | Yes: the result depends on `split`, a stated value, and not on the threads | No | Yes | No |
| Control | No | Yes: `split` is a setting of the deployment | Yes | Partly | Partly |

## 7. Tailor

Each choice below refines option B, with the need it serves.

| Choice | Need |
| --- | --- |
| `run` takes the item `BRIDGE_RUN_SPLIT`. The module opts in for each system, since its code must walk a slice. | Explicit, Modular |
| `split` of the module config is how many slices each split system of the module runs. 1 runs it in one call. 0 is unset and runs as 1, since a host of v0.16.0 leaves the byte 0. | Control |
| `split` takes the byte of padding after `log_level`, so the size of the config stays. It is 1 to 255. | Minimal |
| Slice i of a table of `n` rows is the rows from `n * i / split` to `n * (i + 1) / split`. Each product is of 64 bits, and the division rounds down. | Explicit, Deterministic |
| A module whose `split` is 1 gets the header of 148 bytes, as v0.16.0 lays it. No byte of it moves. | Future-proof |
| A module whose `split` is above 1 gets 152 bytes, and `size` says 152. A `bridge_slice_t` follows the header at 148: `slice` and `slices`, of 16 bits each. The scratch arena begins at 152 in both, so no region moves. | Explicit |
| `bridge_header_t` stays 148 bytes, and `bridge_slice_t` is a struct of its own. A backend rebuilt on the new header file, with no change of its own, still runs each module of `split` 1. | Future-proof |
| A module reads `slice` and `slices` only when `size` is 152. Else it reads slice 0 of 1. | Explicit |
| A released backend refuses the header of 152 bytes with its line, and runs a module of `split` 1 as before. | Portable |
| At a load or a reload, Bridge makes `split` minus 1 more instances, the workers, when the module has a split system. They run no `init`. | Minimal |
| A worker starts as a copy of the own state of the instance of the module, after `init`, and again after each `reload`. | Deterministic |
| The copy is the new backend entry `instance_copy`, which a backend states with `BACKEND_COPY`. A copy that fails fails the load or the reload, with its line. | Explicit |
| A native backend copies nothing: each instance of a library shares its globals. A Wasm backend copies the memory and the mutable globals that the module exports. | Portable |
| What a module changes in its own memory after `init` is not copied. It keeps that state in the world: `docs/extern/bridge_abi.h.md`, *The state of a module*. | Minimal |
| A worker has a private memory of the sizes of the config, with its own scratch arena, log ring, spawn block and room for changes. | Deterministic |
| Slice 0 runs on the instance of the module, and slice i on worker i. So the ids, the scratch and the queue of a slice never depend on the threads. | Deterministic |
| Each hand-out of a slice copies the span region of the module, and the fields of the header that tell its views, into the worker. It copies them only when the module has new views since the last copy. | Fast |
| The barrier applies the changes of the slices in slice order, at the place of the system among the calls. | Deterministic |
| The barrier gives the log lines of the slices in slice order. | Deterministic |
| A failure, `BRIDGE_END` or `BRIDGE_AGAIN` of any slice counts as one of the system. The work limit holds for each slice. | Explicit |
| The slices of one system run at once, on any thread of the pool. A pinned module runs them one after another on its thread. A system of `BRIDGE_RUN_PINNED` does not pin the slices of its module: *The pinned system*. | Fast, Portable |
| A slice writes in place only the rows of its slice. It reads the other rows only of types that the system does not write. | Composable |
| A native split system writes no global of its module. The slices of a native module share its globals and run at once, so such a write is a race. | Deterministic |
| Each state of one call that a backend keeps for a module, as the api of the call, is thread-local or passed in. So no slice reads the api of another. | Deterministic |
| A case on each target checks the rule. Each slice writes a value of its own into `self`, waits on an atomic until the other slice has started, and reads `self` again. | Explicit |
| The false variant of that case keeps `self` a plain global, so one slice reads the value of the other. It fails on each target, Windows too. | Explicit |
| A Wasm split system has no such race: each worker has its own memory and its own globals. | Portable |
| A split system of more than one slice calls neither `alloc` nor `find`. The order of such calls in slices would depend on the threads. The entry refuses the call, and the system fails. | Deterministic |
| Each hand-out gives each worker the place of the access table, the end of the spans and the type lists of its module. These change after the clone. | Deterministic |
| The barrier adds the faults that the changes of a worker met to the module, so each fault counts once for the module. | Explicit |
| Each slice keeps the result of its call apart. After the batch of its level, and before the barrier, Bridge folds the results of the slices into the system, in slice order. | Deterministic |
| A split system writes no singleton and no kept cell in place. It attaches it, and the slices apply in slice order. | Deterministic |
| The idle test, the change ticks and the switch of a system hold for the system, not for each slice. | Minimal |
| The trace gives a begin and an end for each slice, with the name of the system. The profile counts each slice as a call. | Explicit |
| An observer and an exclusive system cannot split. An observer runs at the barrier, and an exclusive system runs alone. | Minimal |
| A load refuses a `split` above 1 on a backend without `BACKEND_SIDE_BY_SIDE` and `BACKEND_COPY`. | Portable |
| `split` of `bridge_module_info_t` tells the host the split of each module, and `slices` of `bridge_system_row_t` tells how many slices each system runs. Each takes bytes of padding, so neither struct changes its size. | Explicit, Minimal |

| Rejected check | Why |
| --- | --- |
| ThreadSanitizer on Linux and macOS | Portable: it does not run on each platform of the project. A module loaded with `dlopen` brings a second runtime, which ThreadSanitizer does not support. BB-Native has no pinned clang. macOS needs its SDK, and Windows has no ThreadSanitizer. |

The header grows only at its end, and only for a `split` above 1. Thus a module and a backend of v0.16.0 run as before at `split` 1.
`BRIDGE_ABI`, `BRIDGE_HOST_ABI` and `BACKEND_ABI` stay 1. The config keeps its size.
A copy costs, for each worker, the bytes of the own memory of the module, at each load and reload. A phase copies nothing.

| Part | What it needs |
| --- | --- |
| BB-Native | The header of 152 bytes, and 148. `BACKEND_COPY`, with an `instance_copy` that copies nothing. The `self` of `bridge_module.h` takes the api of any instance of the module. It is `thread_local`, or a thread key on macOS, where dyld never unloads an image with thread-local variables. A case on each target runs 2 slices, which each write their own value into `self`, wait for the other, and read it again. Its false variant keeps `self` a plain global, and fails. |
| BB-Wasm | The header of 152 bytes, and 148. `BACKEND_COPY`, with an `instance_copy` of the memory and the mutable globals of the module. wasmtime reaches them only through the exports, so the copy takes only those that the module exports. A module of the SDK exports its memory, and its one mutable global, the stack pointer, has its start value after each call. The limit is stated in the document of `wasm_copy.c` of BB-Wasm. That meets Explicit and Portable. |
| Bridge-Host | `split` in the config of each module, 1 by default. |

## 8. Conclusion

Option B, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: a module that does not opt in keeps it. |
| C | A profile where the slices of one system take times that differ by more than the gain, with a scheme of ids for each batch. |
| D | A backend whose instances cannot share the rows of one table. |
| E | A backend whose modules run threads inside the pool, with a stated order of their changes. |

The references give three more behaviors, each with a verdict:

- The index of a table and of a row in a walk: In. The module walks its spans, and a split gives `slice` and `slices`. Need: Explicit.
- Hooks that run before and after the walk of each table: Out, code of the module in its walk. Need: Minimal. It comes back never: the module owns its walk.
- A job system of the host in place of the pool: Out. Need: Control. It comes back if the pool and the jobs of the host fight for the same cores in a measure.

## The pinned system

The question: how does one system run on the thread that loaded its module, while the other systems of the module stay on the pool?
State: decided on 2026-12-14, with `BRIDGE_RUN_PINNED` of Bridge#175. These steps record it.

| Step | Content |
| --- | --- |
| 0. Where it sits | A system that calls into a window or a platform device needs one thread. Before this item, only the key `pinned` gave it, so each system, observer and slice of the module ran on that thread. A split module then lost its pool. |
| 1. The problem | The pool picks the thread of each job. The key `pinned` holds the whole module. A module cannot tell Bridge that one system needs the thread. |
| 2. What is written | `docs/extern/bridge.h.md`, *A pinned module*, puts each system and observer of a pinned module on the thread of the caller of `bridge_run_phase`. |
| 3. References | Unreal Engine 4.27, `FTickFunction` and `bRunOnAnyThread`: `Engine/Source/Runtime/Engine/Classes/Engine/EngineBaseTypes.h:168,214`. A tick function states whether it may run on any thread. Bevy, `NonSend` and `NonSendMarker`: `research/scratch/bevy/crates/bevy_ecs/src/change_detection/params.rs:673-686`, `research/scratch/bevy/crates/bevy_ecs/src/system/system_param.rs:1470-1471`. A system parameter makes the scheduler run that one system on the main thread. |
| 4. The options | A. The current state: the key `pinned` only. B. A fourth item of `run`, `BRIDGE_RUN_PINNED`: the system runs as a shared one, on the thread that loaded its module. C. Two modules: one pinned module for the calls of the platform, and one module on the pool. |
| 5. Overlap | The key `pinned` and its check of the thread of each call already exist. The pool already runs the jobs of the caller first, on the thread of the caller. B uses both, with no new struct. |
| 6. The needs | A fails Fast and Scalable: each system of the module waits for one thread. B meets each need. For Fast and Scalable, the rest of the module keeps the pool. For Explicit, each system states its thread. For Minimal, B adds one item and no field. C fails Modular and Minimal: the state of one module splits in two, and modules share only components. |
| 7. Tailor | A pinned system has the conflicts and the barriers of a shared system. Its job goes to the thread of the caller of `bridge_run_phase`. A module with a pinned system refuses a call from another thread, as a pinned module does. A worker of a split system runs on the pool, also in a module with a pinned system. Only the key `pinned` holds the slices to its thread. |
| 8. Conclusion | B. A comes back for a module that each of its calls holds to one thread: it keeps the key `pinned`. C comes back never: one module with one pinned system does the same. |

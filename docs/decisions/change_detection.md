# Change detection

The question: how does a system walk only the tables whose values changed since its last run?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. The owner asked for it, after comparing Bridge with flecs, Unity Entities, EnTT and Bevy.
Revised on 2026-12-12: the unit of a number is now a tick, not a barrier. *The fault of the count of barriers* tells why.

## 0. Where it sits

A system walks each row of each table that its query matches, at each run of its phase.
Many systems only need the rows whose values changed: a transform, a bound of a shape, a copy to the GPU.
Each project on Bridge meets this, and today each module keeps a copy or a flag of its own to find what changed.
A solution gives a query a term that matches a table only when a column of it changed, with no cost for each row.
It matters now, since `BRIDGE_CHANGED` is a new item of `enum bridge_oper`, and each backend passes the terms on.

## 1. The problem

- Bridge does not know which values a system writes. A system writes a column in place, with no call.
- A write in place raises no event. Thus an observer cannot tell a module that a value changed.
- A mark for each row costs memory for each row, and a check for each row: needs Minimal and Fast.
- A mark by time, or by the order of the threads, gives another result on each run: need Deterministic.
- `validate` hashes the columns to find a stray write. It is a check of debug, with a cost for each byte, and no part of a query.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *observe*
  "A write in place raises no event. To have a new value heard, attach it."
docs/extern/bridge_abi.h.md, *Storage layouts*
  "A system turns a row of a toggle on or off: it writes the bit, with a term of `BRIDGE_WRITE`. No observer hears it."
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "The scheduler reads `access` to know which systems can run at the same time. Nothing else reads it."
docs/extern/bridge_abi.h.md, *Spans*
  "A barrier writes the spans of a query only when its tables changed."
docs/extern/bridge.h.md, *validate*
  "With `validate` on, Bridge hashes each column after each system runs, and compares it to the hash before."
docs/extern/bridge.h.md, *bridge_run_phase*
  "2. At the barrier, Bridge applies the queued changes in the order of the calls, and writes the spans."
docs/intern/storage/storage_inside.h.md, *What storage is made for*
  "The systems are fixed at load. | Matches a table against them once, when it makes the table."
```

## 3. References

Each link was read on 2026-12-10.

| Reference | Unit of a mark | Who marks | A filter of two types |
| --- | --- | --- | --- |
| Unity Entities 1.3, the filters of a query: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-entityquery-filters.html | A version for each chunk and type | A system with write access to the type, also if it changes no value | `SetChangedVersionFilter`: a chunk passes if one of the types changed. Two filters at most. |
| Unity Entities, `ChunkDataUtility.cs`: https://raw.githubusercontent.com/needle-mirror/com.unity.entities/master/Unity.Entities/ChunkDataUtility.cs | The same | `GetEnabledRefRW` marks, so a change of an enabled bit counts. `AllocateClone` and a move of a row mark the chunk where the row goes. | - |
| Bevy 0.20.1, `Changed`: https://docs.rs/bevy/latest/bevy/ecs/query/struct.Changed.html | A tick for each component of each entity | Each mutable access, also with no new value | `Or<(Changed<A>, Changed<B>)>`. It walks each entity, since the filter is not by archetype. |
| Bevy 0.20, `Tick::is_newer_than`: https://docs.rs/bevy/latest/bevy/ecs/change_detection/struct.Tick.html, and `crates/bevy_ecs/src/change_detection/tick.rs:57` | A tick of the world, which each run of a system advances | - | A change is new for a system when its tick is after the last run of that system, and not after this run. |
| Bevy 0.20.1, `MAX_CHANGE_AGE`: https://docs.rs/bevy/latest/bevy/ecs/change_detection/constant.MAX_CHANGE_AGE.html | - | - | A scan clamps old ticks, and a change older than the age is not seen. |
| Bevy 0.20.1, the lifecycle: https://docs.rs/bevy/latest/bevy/ecs/lifecycle/index.html | - | - | No event of a change. An observer hears an insert. |
| flecs v4.2, the queries: https://www.flecs.dev/flecs/Queries.html | A count for each table and component | A query with an out term, when it walks the table. `set` and `modified`. | `ecs_query_changed`. A query that writes a type it filters always sees a change. |
| flecs v4.2, the observers: https://www.flecs.dev/flecs/ObserversManual.html | - | - | `EcsOnSet` comes from `set` and `modified`, and not from a write in place. |
| EnTT v4.0.0, the registry: https://raw.githubusercontent.com/skypjack/entt/master/docs/md/entity.md | One entity | `patch` and `replace` emit `on_update` | A reactive storage, with a set for each entity. |

What the references teach:

- Unity and flecs mark a column of a table, and a write term marks it, also with no new value. Bevy marks each entity, at a cost for each row.
- A clone, and a move of a row, mark the column where the row arrives in Unity.
- A filter of two types passes when one of them changed, in Unity and in `Or` of Bevy.
- None hears a write in place with an observer.
- A system that writes a type and filters it sees its own writes in flecs and in Unity.
- In Bevy, each filter sees each change once, since its own last run, in any order of the systems and across frames.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: each module keeps its own mark | No change of Bridge. | Each module writes a flag or a copy for each row, and walks each row to find it. | Each module that needs a change keeps its own mark, and walks each row to find it. |
| B. A number for each column of each table, set by the systems with a write term, and a term that reads it | No cost for each row. A table that did not change costs one compare. | Coarse: a write of one row marks the whole column. | A system skips each table whose column did not change, at one compare for each table. |
| C. B, with a mark for each row | A system walks only the changed rows. | Memory and a store for each row, also for a type that no query filters. | A system walks only the changed rows, and each row of each type pays memory and a store. |
| D. An event `BRIDGE_ON_CHANGE` for each row that a system wrote | An observer hears a write. | Bridge does not know which row changed, so each row of a marked column is an event. The list of an observer has no bound. | An observer hears each row of each written column, in a list with no bound. |

## 5. Overlap

- `col_hash` of storage keeps a hash for each table and type, for `validate`. It has the shape that a number for each column needs, but it serves the check of debug alone.
- `touched` and `dirty` of storage tell which tables changed their rows at a barrier. They say nothing of the values.
- The query slot of a system already holds a list of tables. A filter writes fewer tables into the same room.

Thus no part of Bridge tells a system which values changed. Option B adds one number for each column, beside `columns`.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a walk of each row | Yes: a compare for each table | Partly: a store for each row written | No |
| Scalable | No | Yes: the cost grows with the tables a system matches | Partly | No: an event for each row |
| Future-proof | No | Yes | Yes | Partly |
| Modular | Yes | Yes | Yes | Yes |
| Composable | Partly: each module has its own marks | Yes: a mark of one module serves each module | Yes | Yes |
| Extensible | Yes | Yes: a module can still keep finer marks | Yes | Yes |
| Minimal | No: the same work in each module | Yes: one item, one number for each column | No: memory for each row | No |
| Explicit | Yes | Yes | Yes | Yes |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes: counted in barriers | Yes | Yes |
| Control | Yes | Yes, with a setting for its memory | No | No |

## 7. Tailor

Option B is the base. For each fork, the table states the choice and the need behind it.

| Fork | Decision | Need |
| --- | --- | --- |
| The unit of a number | A tick of the world, `ticks`. Each level of systems, each barrier and each toggle of the host takes one tick: *The fault of the count of barriers*. | Deterministic |
| The memory | One `uint32_t` per table and type, the shape of `columns`. A key of the deployment, `track_changes`, turns it on. At `BRIDGE_FALSE`, Bridge takes no memory and refuses each term of `BRIDGE_CHANGED`. | Control |
| The operator | `BRIDGE_CHANGED`, 4: the entity carries the component, as with `BRIDGE_AND`, and the table matches only by the rule of *The match*. | Minimal |
| Who marks | Each system that ran marks, for each term of `BRIDGE_WRITE`, the column of that type in each table of its spans. A write of one row marks the column. | Fast, Minimal |
| An attach | Marks the column where the barrier writes the value. A detach and a destroy mark nothing: a value that goes is no new value. A toggle that the host turns with `bridge_write` marks its column too. | Explicit |
| A row that moves | The column where it arrives takes the larger of the two numbers. Thus a change follows the row, and no system misses it. | Deterministic |
| A new table | Its numbers start at 0, also when it takes the id of a table that storage gave back. The rows that arrive set them. | Deterministic |
| A toggle | The column and its bits are one column. A write term marks it, also when the system writes only a bit. An attach marks it. | Minimal |
| A sparse set | A write term or an attach marks the table of the set. `BRIDGE_CHANGED` can be the one term that selects, as `BRIDGE_AND`. | Minimal |
| A singleton and direct-indexed | No term of `BRIDGE_CHANGED`: `add_system` refuses each term of such a type that is not `BRIDGE_OPTIONAL`. Such a type is stated `BRIDGE_OPTIONAL`, and selects no table. A module that needs a change keeps a count in the value. | Minimal |
| Two terms of `BRIDGE_CHANGED` | The table carries each of them, and one of them at least changed. Thus one system recomputes from any of its inputs. | Extensible |
| The first run | A system that never ran matches each table that its terms match. So does a system that did not run for 2147483648 ticks. A reload makes the system anew, so its next run is a first run. | Explicit |
| `BRIDGE_IDLE_SKIP` | Reads the rows of the tables that the terms match, before the filter. A filtered system with no changed table still runs, and walks no span. | Explicit |
| Its own writes | A system does not see its own writes at its next run, as in Bevy. Each other filter sees them once. Else a system that filters and writes a type would run on each table at each frame. | Fast |
| An observer | No `BRIDGE_ON_CHANGE`, and `observe` refuses `BRIDGE_CHANGED`. The changes of the modules bound the list of an observer, and a mark for a column has no such bound. | Scalable |
| `validate` | Stays as it is: a check of debug. It reads no number, and writes none. | Modular |

### The match

Each level of systems runs at a tick `now` of the world, `ticks`. After the level, its systems give `now` to the columns that they wrote, and `ticks` grows by 1.
A barrier gives `ticks` to the columns that it changes, and then `ticks` grows by 1. So does a toggle that the host turns.
`seen` is the tick of the last run of a system, and `ran` tells whether it ran once.
A column has changed for a system when its number is after `seen`, and not after `now`, as `Tick::is_newer_than` of Bevy.

```pseudo
FUNCTION has_changed(number : U32, seen : U32, now : U32) RETURNS BOOLEAN
   IF NOT ran THEN
      RETURN TRUE
   ENDIF
   IF now - seen >= 2147483648 THEN
      RETURN TRUE
   ENDIF
   RETURN now - number < now - seen
ENDFUNCTION
```

The subtractions are modulo 2 to the power 32. Thus the count can wrap, and a compare stays right for 2147483648 ticks.
A column that did not change for 2147483648 ticks can read as changed: Bridge gives more tables then, and never fewer.
The two runs of a system bound each change once, so each filter sees each change once, in any order of the systems.
A number equal to `seen` is a write of the last run of the system itself, so it does not see it.
No other system of its level writes a type that it reads, since the scheduler orders them.

A number equal to `now` comes only from an apply in an exclusive system. That apply gives the tick of its level, and the slot is filtered again.
Thus the system sees the change in the same call. At its next run the number equals `seen`, so it does not see it twice.

### The query slot

A barrier writes the spans of each query as now: each table that the terms match, with no filter.
Just before a system with a term of `BRIDGE_CHANGED` runs, Bridge writes in its query slot the tables that pass the match.
They are fewer or the same, so they fit in the room that the barrier gave the slot. `spans` tells how many.

A filter after a writer in the same phase sees the writes of this run. A filter before it sees them at its next run.
The cost is a compare for each table of the slot, and the system then walks fewer tables.

### The fault of the count of barriers

Up to v0.15.0, a number was a count of barriers. A system gave the next barrier to the columns that it wrote, after its level.
A filter after a writer in the same phase saw that number as later than its run, so it skipped the table.
At the next frame the writer ran first again, and its new number hid the old one. A filter after a writer that runs each frame never saw its changes.
The cases of v0.15.0 showed it: a filter before the writer saw 1 changed table, and a filter after it saw 0.

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| E. The count of barriers, as up to v0.15.0 | No new count. | A filter after a writer in its phase misses the changes of a writer that runs each frame. | Some filters never see some changes. |
| F. The marks of a phase apply after the phase | Each system of a phase sees the same numbers. | A filter after a writer reads the new values, but sees the change a frame late. The order of the systems changes the frame where a change shows. | Each change shows once, a frame late for a filter after the writer. |
| G. A tick for each level, barrier and toggle of the host, as the ticks of Bevy | Each filter sees each change once, since its own last run, in any order. No cost for each row. | One more `uint32_t` in the world. The age of a run counts in ticks, which grow faster than barriers. | Each filter sees each change at its first run after the change. |

| Need | E | F | G |
| --- | --- | --- | --- |
| Fast | Yes | Yes | Yes: an add for each level |
| Deterministic | Yes | Yes | Yes: the levels run in a fixed order |
| Explicit | No: a change can stay hidden | Partly: a change shows late | Yes |
| Minimal | Yes | Yes | Yes: one count |

Option G is chosen. A level of the scheduler runs its systems at once, so it takes one tick, where Bevy takes one for each system.

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | A `uint32_t` for each table and type while `track_changes` is on. A store for each table and write term of a system that ran. A compare for each table of a filtered slot. Nothing for each row. |
| BB-Native | `BRIDGE_CHANGED` in the native SDK, where it names the operators of a term. |
| BB-Wasm | `BRIDGE_CHANGED` in the SDK. The check at load does not change. |
| A host | `track_changes` in its `bridge_config_t`: Bridge refuses it unset, as each flag. |

### The versions

Both seam numbers, `BRIDGE_ABI` and `BRIDGE_HOST_ABI`, keep the value 1 until their seams are complete: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.
`bridge_config_t` gets `track_changes` in its padding, so its size does not change.

## 8. Conclusion

Option B is chosen, as *7. Tailor* shapes it: one number for each column, counted in ticks, and the operator `BRIDGE_CHANGED`.

- Option A is rejected: each module would do the same work. A module that needs a mark finer than a column still keeps one. It comes back for a deployment that sets `track_changes` to `BRIDGE_FALSE`.
- Option C is rejected: it takes memory and a store for each row, also for a type that no query filters. It comes back if filtered systems change few rows of large tables. A walk of a marked column then costs more than marks of rows.
- Option D is rejected: an observer hears an attach, and a system with `BRIDGE_CHANGED` sees a write in place. It comes back if Bridge learns which row a system wrote, such as through an entry that each write goes through.
- Option E is rejected: a filter after a writer in its phase can miss each change. It comes back if no phase holds a filter after a writer of its type.
- Option F is rejected: a change shows a frame late, by the order of the systems. It comes back if the systems of a level must see their changes only at the end of the phase.
- A system that sees its own writes, as in flecs and Unity, is rejected. It comes back if a system must react to its own writes, such as a pass that runs until no row changes.

Other behaviors of the references, each with its verdict:

- The reactive storage of EnTT, a set of the entities that changed: Out, as option C. It comes back on the condition of option C.
- `AllocateClone` of Unity marks the chunk where the clone goes: In, and Bridge does it. A clone marks each column where the barrier writes it.
- A filter of structural change, as the order version of Unity, the counters of flecs and `ChunkSerialModificationNumber` of Mass: Out, by Minimal. An observer hears each attach, detach and destroy. It comes back if a system must skip each table whose rows did not move. An observer must then cost more than a number for each table.
- `set_if_neq` and `bypass_change_detection` of Bevy: Out. A mark comes from the write term of a system that ran, not from a store. Thus a compare of values saves no mark. A write with no mark would hide it from each filter: Explicit. They come back with option C.
- `Added` and `Spawned` of Bevy, as a term of a query: Out, by Minimal. An observer of `BRIDGE_ON_ATTACH` hears each attach, and an attach marks its column. It comes back if one span must hold just the rows added since the last run of a system, and an observer list costs more.

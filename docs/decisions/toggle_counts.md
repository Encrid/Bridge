# The count of a toggle

The question: how does a walk of a toggle skip the rows that are off, without a test of each bit?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*.
Changed on 2026-12-12: the barrier counts each live table, not only each touched table.

## 0. Where it sits

A toggle is a column of a table, and its bits say which rows are on.
A system writes a bit in place under its write term, and no barrier sees the turn.
Each walk tests the bit of each row. Nothing tells it that a table has no row on, or only rows on.

Any project on Bridge that turns a component on and off meets this, in each walk of that component.
A solution gives each walk a count of the rows on. A walk then skips a table with none, and reads a table with all on as a plain column.

## 1. The problem

- A table with each row off costs a walk of its bits for nothing.
- A table with each row on costs a test for each row, where a plain loop would do.
- The module writes the bits itself, so Bridge does not see a bit change when it happens.
- A system that reads the toggle runs after the system that writes it in the same phase. A count from the barrier is then old.
- A module can write a bit with no term of `BRIDGE_WRITE`, and then no level counts it. A count of the touched tables only never sees that write.

## 2. What is written

```text
docs/extern/bridge_abi.h.md, *Storage layouts*
  "A toggle: the uint32_t 16 bytes before the column holds where its bits are. Bit r tells whether row r is on."
docs/extern/bridge_abi.h.md, *Storage layouts*
  "A system turns a row of a toggle on or off: it writes the bit, with a term of BRIDGE_WRITE. No observer hears it."
docs/extern/bridge_abi.h.md, *Conflicts*
  "Two systems conflict when one writes a component that the other reads or writes, as their terms tell."
```

## 3. References

The research reports of `D:/Work/m42/research` hold these references, read on 2026-12-10.

| Reference | What it does |
| --- | --- |
| Unity Entities, `IEnableableComponent`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/components-enableable-intro.html | 16 bytes of bits and a count of the rows off, for each type in each chunk. The call that turns a bit updates the count at once. A query skips a chunk with none on, and walks a chunk with all on as dense. |
| flecs, `CanToggle`: https://github.com/SanderMertens/flecs/blob/master/docs/ComponentTraits.md | A bitset column for each toggled type in a table. The query walks the runs of bits that are on. |
| Bevy, `Disabled`: https://github.com/bevyengine/bevy/blob/main/crates/bevy_ecs/src/entity_disabling.rs | No bit: an entity that is off moves to another archetype. |

What the references teach:

- Unity keeps the count exact because each turn goes through its call. Bridge has no such call, so it must count where it knows a turn can have happened.
- A count gives both fast paths: none on, and all on. The bits stay for a table that mixes them.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: the module tests each bit | Nothing to count. | Each walk tests each row. | Each walk tests each row, also of a table with none on. |
| B. Bridge counts at each barrier, and leaves a table out of the spans when none is on | A walk never meets a table with none on. | The count is old after a system of the phase writes bits, so a reader misses rows. The spans change when a count meets 0. | A walk skips each table with none on, and a reader can miss the rows that its phase turned on. |
| C. Bridge counts at each barrier, and after each level where a system with a term of `BRIDGE_WRITE` on a toggle ran. The count goes in the header of the column | Each reader sees an exact count, since the scheduler keeps the writer of a toggle and its reader in two levels. No span changes. | A count for each table of each writer, after its level. | Each reader sees an exact count, and the spans stay. |
| D. An entry that turns a bit and updates the count, as Unity | Exact at each write. | A call for each bit, and a call costs most in WebAssembly. A module that writes the bit itself still breaks the count. | An exact count at each write, at a call for each bit. |

## 5. Overlap

- The header 16 bytes before the column has 12 bytes that nothing uses.
- `storage_end_publish` already walks each touched table at the barrier.
- `storage_count_off` already walks each live table, for a reload that drops a toggle.
- `schedule_run_batch` already walks each system that ran, after its level.
- A system already states its terms of `BRIDGE_WRITE`, and the scheduler keeps a writer and a reader of one type in different levels.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a test for each row | Yes | Yes: a count of 64 rows for each word | No: a call for each bit |
| Scalable | Partly | Yes | Yes: bounded by the rows of the tables of each writer | Yes |
| Future-proof | Yes | Partly | Yes | Partly |
| Modular | Yes | Yes | Yes: no entry | No: each backend ships the entry |
| Composable | Yes | Yes | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | Partly | Yes: 4 bytes of a header that is there | No |
| Explicit | Yes | No: a count that can be old | Yes: exact for each reader | Partly |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes | Yes |
| Control | Yes | Yes | Yes | Yes |

## 7. Tailor

Option C is the base, and each choice names its need.

| Choice | Need |
| --- | --- |
| The count sits in the header of the column, in the 4 bytes after where the bits are. | Minimal, Portable |
| Bridge counts each toggle of each live table at the barrier, before the observers run. A table that no change touched counts too. | Explicit |
| After each level, Bridge counts again what its writers of toggles could have turned: the tables of their spans. | Explicit, Fast |
| With no row on, a walk passes the table. With each row on, it reads the column with no test. Else it tests the bits. | Fast |
| A query still matches a table by its components, and not by its bits. So the spans do not change when a bit does. | Minimal, Deterministic |
| A bit written outside of a write term leaves the count old until the next barrier. The docs say so. | Explicit |

The barrier walks the types of each live table, and counts 64 rows for each word of each toggle.
A table with no toggle costs only the walk of its types.

No field of a struct of the ABI changes, so `BRIDGE_ABI` stays 1. A walk of a backend reads the count: BB-Native and BB-Wasm each gain that test.

## 8. Conclusion

Option C, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: a module can still test each bit. |
| B | A count that a writer cannot make old, such as an entry that each write goes through. |
| D | A backend where a call costs less than a count, and a module that never writes a bit itself. |
| C with a count of the touched tables only, at the barrier | Bridge refuses a write of a bit with no write term, and the count of each live table shows in a profile. |

`Disabled` of Bevy, an entity that each query skips unless it names the filter: Out. A filter that holds by default gives a meaning to an absence: Explicit. A module does the same with a tag type and a term of `BRIDGE_NOT`. It comes back if a project must hide an entity from modules that never name its tag, such as mods built before it.

A toggle as a bit of the id, as flecs gives, and the storage policies of EnTT: Out. A toggle is the storage layout of its type, and a removed row leaves no hole. Need: Minimal. It comes back if the count of a toggle costs more, in a measure, than a bit of the id.

# Access checks

The question: how does a backend learn which types the running system may read and write in place, to refuse the others?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A system reads and writes the values of its terms in place, through the capability table: `docs/extern/bridge_abi.h.md`, *Storage layouts*.
The scheduler keeps two systems apart when one of them writes a type that the other reads or writes, by their terms.
`write` of the header is a grant of the module, and not of the system that runs.

## 1. The problem

- A system can write a type in place with no term of `BRIDGE_WRITE`, if its module holds the grant. Both backends let it through.
- Such a write escapes the scheduler, so it can race with a system of the same level that reads the type. The result then depends on the threads.
- A system can read a type with no term at all, and race the same way with a writer.
- `validate` finds a stray write only after the system, and only in the columns of the tables. The cells of a direct-indexed type and of a singleton escape it.
- The header tells which system runs, and nothing of its terms. A backend has nothing to check a read or a write against.

## 2. What is written

```text
docs/extern/bridge.h.md, *validate*
  "Each module writes a column in place. Its grant bounds what it can write, and a term of BRIDGE_WRITE is not needed for the write."
docs/extern/bridge_abi.h.md, *bridge_header_t*
  "write: Where a uint32_t for each declared type begins: 1 if the module can write the type, and 0 if not."
docs/extern/bridge_abi.h.md, *bridge_header_t*
  "system: The slot of the system that runs, among the systems or the observers of the module."
```

## 3. References

The references below come from the research reports of `D:/Work/m42/research`, read on 2026-12-10.

| Reference | What checks the access of a system |
| --- | --- |
| Unity Entities, the safety system: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-safety.html | `AtomicSafetyHandle` checks each read and write of a job against what it declared, `[ReadOnly]` or not. Only the Editor and development builds pay for it. |
| Bevy, `FilteredAccess` and the system parameters: https://docs.rs/bevy/latest/bevy/ecs/query/struct.FilteredAccess.html | A system gets a `&mut T` only through a parameter that declares it. The type system refuses an undeclared write, and the schedule checks conflicts of the declared access. |
| flecs, readonly mode and `ecs_exclusive_access_begin`: https://www.flecsdocs.net/docs/Systems | The world is readonly during a pass. Debug builds check which thread holds the world, and not which term a system wrote. |

What the references teach:

- An engine checks each access against what the system declared, in the place that makes the access. For Bridge, that is the backend.
- The check costs a load and a compare for each access, so Unity pays it only in checked builds.
- No reference stops a native module that writes raw memory. The check finds a fault of honest code; `validate` finds a raw write after the fact.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: the grant of the module | No cost. | A system writes what it did not declare, and races. | No cost, and a system can write what it did not declare. |
| B. An entry that reads or writes a value, checked by Bridge | Bridge checks each access itself. | A call for each access, where a system now reads memory. | Bridge checks each access, at a call for each one. |
| C. A row of access per system in the private memory, and its offset in the header while it runs | A backend checks each access with one load. Bridge stores one offset at each call. | A byte per declared type and per system or observer. | Each access is checked with one load, in each deployment. |
| D. C, with the rows laid only while a deployment key turns them on | No cost while it is off. | One more key. A deployment that turns it off trusts each module. | Checked access while a key turns it on, and trust in each module while it is off. |

## 5. Overlap

- `run_system` of the dispatch already writes `system` and `observer` of the header before each call. A third store is the only cost of a call.
- The terms of each system already name a declared type and its access: `system_term_t`.
- The span region already holds the tables of the module that a layout writes: `column_base`, `kept`, `stride`, `write` and `kind`.
- `validate` already hashes each column of each table, sparse sets included.

Thus the rows reuse the terms, the layout of the span region and the store of the dispatch. None of them is a second copy of a list.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Yes | No: a call for each access | Yes: one load for each access | Yes |
| Scalable | Yes | No | Yes: the rows grow with the systems and the types | Yes |
| Future-proof | No: each new way to reach a value races | Yes | Yes | Yes |
| Modular | Yes | Yes | Yes | Yes |
| Composable | No: a mod breaks the order of another module | Yes | Yes | Partly: a deployment with it off trusts each mod |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | No | Yes | No: a key for a check that each deployment needs |
| Explicit | No: a write that no term states | Yes | Yes | Partly |
| Portable | Yes | Yes | Yes: a byte array that each backend reads | Yes |
| Deterministic | No: the race | Yes | Yes | Partly |
| Control | No | No | Yes: the cost is bounded by the budget | Yes |

## 7. Tailor

Option C is the base. Each choice names the need it serves.

| Choice | Need |
| --- | --- |
| The rows are always laid: the check closes a hole of the sandbox, so no deployment opts in to it. | Composable, Deterministic |
| A row byte is 0 for no term, and `BRIDGE_READ` or `BRIDGE_WRITE` as the terms state. | Minimal, Portable |
| A term of `BRIDGE_NOT` gives 0. An optional term gives its access, since the system reads the value where it is. | Explicit |
| `access` of the header is where the row of the system that runs is, in the private memory. It is 0 between two calls and in a call of the life cycle. | Explicit |
| At 0, a backend checks only the grant, as now: `init`, `reload` and `shutdown` run alone. Thus outside a system, the namespace and the grants of a module bound what it reads and writes. No system runs beside it, so no order of the scheduler is at stake, and the grant alone guards the other modules. | Explicit |
| A backend refuses a read of a type at 0, and a write below `BRIDGE_WRITE`, like a write with no grant. | Explicit, Deterministic |
| `validate` covers direct-indexed and singleton cells too, so a raw write to them draws the warning. | Explicit |
| `validate` hashes the bits of a toggle column with its values. A bit turned with no term of `BRIDGE_WRITE` draws the warning. | Explicit |
| The header grows to 136 bytes and states its size in `size`. Each backend refuses a size it was not built for. | Explicit, Deterministic |
| A backend reads where the scratch arena begins from `scratch` of the header, and never from a constant. | Future-proof, Portable |

### The cost

| Cost | Size |
| --- | --- |
| Memory | A byte per declared type, per system and observer, in the span region. 64 types and 32 systems take 2 KiB. |
| Bound | `[budget] types` times `[budget] systems` for each module, under the span region that the module states. |
| Each barrier that lays a module out | One pass over the terms of its systems. Other barriers write no row. |
| Each call | One store into the header. |
| Each access | One load of a byte and one compare, in the backend. |

The rows are smaller than `column_base` while a module has fewer than 4 systems and observers for each table id.
Bridge pays the memory, the pass and the store. The check of each access runs in the backend, and its native bench times it.

The bench of BB-Native ran a release build on a quiet machine: 5 runs of 201 rounds, the check on and off in turns.

| Access | With the check | Without it | Cost |
| --- | --- | --- | --- |
| GET | 1342 ps | 887 ps | +455 ps, +51% |
| SET | 2340 ps | 1478 ps | +868 ps, +59% |

Span walks are the fast path. A hot loop walks a column through its spans, and a walk skips the check of each access.
GET and SET name one cell, so they pay under 1 ns each. Deterministic and Explicit outweigh that cost.
The conflicts of the scheduler must match what each system really touches. Thus the check is accepted, and no key turns it off.

### Trust

BB-Wasm reads and writes the shared memory in its host helpers, outside the guest. Its check holds against any guest.
BB-Native runs code in the process, so its check finds a fault of honest code: `docs/extern/bridge.h.md`, *Trust and isolation*.
`validate` finds a raw write after the fact, in each storage kind.

| Backend | What it needs |
| --- | --- |
| BB-Native | GET and SET of the SDK read `access` of the header. Above 0, they refuse a read at 0 and a write below `BRIDGE_WRITE`, with the trap of a refused write. `instance_create` refuses a `size` other than 136. |
| BB-Wasm | The same in each host helper that reads or writes a value or a toggle bit for a guest, and the same refusal of `size`. |
| Bridge-Host | Nothing. |

## 8. Conclusion

Option C, with the choices of *7. Tailor*. `BRIDGE_ABI` stays 1, since the seam is not complete.

An older backend does not know `size`. So the backends move in lockstep with this version of Bridge, and a backend of a 128-byte header never pairs with it.
`docs/extern/bridge.h.md`, *validate*, said that a write needs no term of `BRIDGE_WRITE`. That is no longer so.

| Option | The condition that brings it back |
| --- | --- |
| A | None: a write that escapes the scheduler is a fault. |
| B | A backend that cannot read the private memory between two calls. |
| D | A profile that shows the rows or the check as a cost that a deployment must drop. |

flecs checks in debug builds which thread holds the world: In, and Bridge does it in each build. A call of the world from another thread, while a call runs, gives -1: `docs/extern/bridge.h.md`, *The library*.

A run on one thread, as each reference gives: In. A world of one thread runs each system on the thread of the host, in a fixed order: `docs/extern/bridge.h.md`, *The threads*. Need: Control.

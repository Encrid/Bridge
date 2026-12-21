# The docs that disagree with the code

The question: where the docs and the code of Bridge disagree, which one changes?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*. Built in v0.12.0. Recorded on 2026-12-21.

## 0. Where it sits

The extern docs are the contract of Bridge with a host and a module. A user builds on what they say.
The research pass of 2026-12-10 found four places where they said one thing and the code did another.
A module that trusts a wrong statement fails in a way that its author cannot find in the docs.

Each project on Bridge meets this when it relies on one of the four statements.
A solution makes the docs and the code agree in each place, and gives each place a case.

## 1. The problem

- A query of only `BRIDGE_OPTIONAL` terms: the docs said it "matches each table". The code matches no table of a sparse set, since `terms_read` needs a term of `BRIDGE_AND` for a set table.
- The writes of the spans: the docs claimed that a barrier writes the changes only. The code wrote each span of a module when one of its queries changed.
- The state of a phase: the docs said a system "sees the same state of the world for the whole of a phase". The levels run one after another on one memory with no copy, so a later level sees the writes in place of an earlier one.
- Who writes in place: the docs said "Only a native module can write a column in place". Elsewhere they let any system write toggle bits in place. The core has no rule by backend: it gives a cell of `write` to each module, and `validate` scans for each backend.

## 2. What is written

```text
docs/extern/bridge_abi.h.md, *bridge_term_t*
  "A query whose terms are all of BRIDGE_OPTIONAL matches each table of an archetype, and its walk reads each one."
  "It matches no table of a sparse set."
docs/extern/bridge.h.md, *bridge_run_phase*
  "A system sees the same entities, tables and rows for the whole of a phase."
  "A value that a system writes in place is there at once. A system that runs after it in the phase reads it, since Bridge copies no column."
docs/extern/bridge.h.md, *validate*
  "A backend refuses a write in place that the terms of the running system do not state"
docs/intern/storage/storage_spans.c.md, *Where the spans go*
  "At a barrier, storage writes the spans of a system only when the system reads other tables than it did"
```

These are the texts after the fix. The texts before it are in *1. The problem*.

## 3. References

The research report `D:/Work/m42/research/bridge.md`, the rows named Docs vs code, lines 109 to 112, read on 2026-12-10.

| Reference | What it says |
| --- | --- |
| Bridge, all-optional query: `docs/extern/bridge_abi.h.md` and `src/storage/storage_table.h` | The docs said that the query matches each table. The code excludes the tables of sparse sets. |
| Bridge, span writes: `docs/extern/bridge_abi.h.md` and `src/storage/storage_spans.c` | The docs said that a barrier writes only what changed. The code wrote each span of a module. |
| Bridge, the same state for a phase: `docs/extern/bridge.h.md` and `src/schedule/schedule_run.c` | True for the structure only. A later level sees the writes in place of an earlier level. |
| Bridge, who writes in place: `docs/extern/bridge.h.md`, `docs/extern/bridge_abi.h.md` and `src/storage/storage_cells.c` | The docs gave the write in place to native modules only. The core gives a cell of `write` to each module. The research asked if the rule lives in BB-Wasm. |

What the reference teaches:

- In each place, either the docs or the code is wrong for the needs. The fix is not the same in each place.
- The research pass is the only check that found them. A case for each place keeps them from coming back.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: leave both | No work. | Four statements that a user cannot trust. | A module that trusts the docs fails in four places. |
| B. Change the docs in each place, to say what the code does | No change of behavior, and no risk to a module that works. | A place where the code is wrong for the needs stays wrong. | The docs agree with the code, and a wrong behavior can stay. |
| C. Change the code in each place, to do what the docs say | The docs stay as they were. | A copy of the columns for each level, and a match of set tables that changes the meaning of a query. | The code agrees with the docs, at a cost in a round. |
| D. Judge each place by the needs, and change the docs or the code, as the needs say | Each place gets the side that meets the needs. | A decision in each place. | The docs agree with the code, and each place meets the needs. |

## 5. Overlap

- `docs/decisions/span_writes.md` changes the code of the span writes.
- `docs/decisions/access_checks.md` makes each backend refuse a write in place that the terms do not state.
- `docs/decisions/sparse_terms.md` gives how a system walks a sparse set.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Yes | Yes | No: a copy of columns for each level | Yes |
| Scalable | Yes | Partly: the span writes stay a cost of each system | No | Yes |
| Future-proof | No | Partly | Partly | Yes |
| Modular | Yes | Yes | Yes | Yes |
| Composable | Yes | Yes | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes | No | Yes |
| Explicit | No: four wrong statements | Yes | Yes | Yes |
| Portable | No: a rule by backend in the docs | Yes | No: a rule by backend in the code | Yes: no rule by backend |
| Deterministic | Yes | Yes | Yes | Yes |
| Control | Yes | Yes | Yes | Yes |

## 7. Tailor

Option D is the base. Each place names its side and its need.

| Place | Side | Need |
| --- | --- | --- |
| All-optional query | The docs. Such a query meets the tables of the archetypes, but never the table of a sparse set. A table of a set needs a term that selects it. | Explicit, Minimal |
| Span writes | The code: `docs/decisions/span_writes.md`. The docs keep "only what changed". | Fast, Scalable |
| The same state for a phase | The docs. A phase holds the same entities, tables and rows. A value written in place is there at once for a later system. | Fast: no copy of a column |
| Who writes in place | The docs. Each module writes in place what its terms state, and each backend refuses the rest. | Portable, Explicit |

Each place has a case:

| Place | Case |
| --- | --- |
| All-optional query | `BRIDGE_OPTIONAL-a-query-of-only-optional-terms-walks-each-table`, and `BRIDGE_OPTIONAL-a-query-of-only-optional-terms-meets-no-entity-of-sets-alone` of `tests/shared/cases/seam.toml` |
| Span writes | `storage-publish-a-shorter-list-stays-in-its-place` and the 3 cases after it, of `tests/shared/cases/storage.toml` |
| The same state for a phase | `add_system-before-orders-two-systems-that-conflict` of `tests/shared/cases/seam.toml`: `more` reads the value that `twice` wrote in place, in the same phase, so `show` reads 3 |
| Who writes in place | `access-a-write-under-a-read-term-trapped` of `tests/shared/cases/seam.toml`, and the other cases of `docs/decisions/access_checks.md` |

No struct of the ABI gains or loses a field. Thus `BRIDGE_ABI` is still 1.

## 8. Conclusion

Option D, with the sides of *7. Tailor*. Built by PR #120, for the docs, and PR #124, for the span writes, of v0.12.0.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: a wrong statement fails each user who trusts it. |
| B | A place where the code meets the needs and only the docs are wrong. D then takes the docs, as B does. |
| C | A place where the docs meet the needs and only the code is wrong. D then takes the code, as C does. |

The verdicts on each part of the reference:

- The docs said that an all-optional query matches each table: In, as changed. They now say each table of an archetype and no table of a sparse set.
- The code excludes the tables of sparse sets from an all-optional query: In. An entity of sets alone is in no table, and a query that selects no set does not walk one.
- The docs said that a barrier writes only what changed: In. The code now does so: `docs/decisions/span_writes.md`.
- The code wrote each span of a module when one query changed, the old state: Out, by Fast and Scalable: `docs/decisions/span_writes.md`.
- The docs said that a system sees the same state for the whole of a phase: In, as changed. They now say the same entities, tables and rows.
- A later level sees the writes in place of an earlier level: In. Bridge copies no column, by Fast. The docs state it.
- The docs gave the write in place to native modules only: Out, by Portable. The terms of a system bound its writes in place, for each backend.
- The core has no rule by backend, gives a cell of `write` to each module, and `validate` scans for each backend: In. That is the rule now stated.
- The rule lives in BB-Wasm, if anywhere: Out, by Portable. Each backend checks the rows of access that the core publishes: `docs/decisions/access_checks.md`.

# The gap of the failure records

The question: how often does Bridge write the record of a failure that repeats?
State: decided on 2026-12-21, by the owner, and checked by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A system that fails writes `system '<system>' failed: <reason>` at once, at each run that fails.
A barrier that cannot apply a change of a module writes its record at once too, at each barrier.
A failure that repeats in each round then writes a record in each round, and floods the log of the host.

The perf round of Bridge-Unreal, on 2026-12-21, met a failed attach and read the doc as if Bridge logged a failure only at a stop.
The owner then decided: log each failed call when it happens, at most once a second for each module and call, and keep the count at the stop.
A solution writes the first record of a failure at once, holds back the records that follow within a gap, and counts them.

## 1. The problem

- A failure that repeats in each round writes a record in each round: 60 records a second at 60 rounds a second.
- A host that writes each record to a file, or to a screen, pays for each one, in the round.
- A record held back must not hide the failure: the count of the failures must stay, and the next record must tell how many were held back.
- The gap is a measure of time, so the records of one run can differ from the records of another.
- A host must state how long the gap is, and a test must be able to see each record.

## 2. What is written

```text
docs/extern/bridge.h.md, *Failures*
  "Bridge counts each system and each observer alone against max_system_failures."
  "The barrier that stops the module gives its log lines to the sink of the host after the record of the stop."
docs/contributing/needs.md, *The needs*
  "Deterministic: ... A measure of time is no result."
  "Control: ... A limit or a feature that costs time or memory is a setting."
```

## 3. References

| Reference | What it does |
| --- | --- |
| Bridge-Unreal, `FBridgeWorld::Warn`: `src/unreal/Source/BridgeUnreal/Private/BridgeWorldRefusal.cpp` of Bridge-Unreal | A warning of one place is written at most once a second, and the others are dropped. |
| Linux, `printk_ratelimit` and `pr_warn_ratelimited`: https://www.kernel.org/doc/html/latest/core-api/printk-basics.html | A burst of records in an interval, then the others are dropped. A later record tells how many were suppressed. |

What the references teach:

- A limit by time is the common form, and the next record tells how many were held back.
- A limit in the host, as in Bridge-Unreal, works for one host only. In the library, each host gets it with no work.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: a record for each failure | Each failure is in the log. | A repeating failure floods the log of the host, and costs the host in the round. | A host that runs a failing module writes a record in each round. |
| B. A gap of time for each system, observer and fault of a module, in Bridge, a setting of the world | The first record at once, then at most one in each gap, with the count held back. Each host gets it. | A read of the clock for each failure. The records of a run hang on time. | A repeating failure writes one record in each gap, and the count stays. |
| C. A gap counted in rounds, not in time | The records are the same on each run. | A round has no fixed length, so the gap in seconds changes with the host. The owner asked for a second. | A gap that is short on a fast host and long on a slow one. |
| D. Leave the limit to the host | No change of Bridge. | Each host writes its own limit, and a host must tell one failure from another. | Each host limits its records in its own way. |

## 5. Overlap

- `say_about` already writes each record of Bridge to the sink of the host.
- `count_failure` already counts each failure of a system against `max_system_failures`. The gap does not change the count.
- `say_unapplied`, `say_barred` and `say_unhanded` already write the faults of a module at a barrier.
- Bridge-Unreal already limits its own warnings to one a second for each place: `FBridgeWorld::Warn`.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a record for each failure | Yes: a record in each gap | Yes | Partly: Bridge still formats each record |
| Scalable | No: grows with the rounds | Yes: grows with the failing systems | Yes | Partly |
| Future-proof | Yes | Yes | Partly | Yes |
| Modular | Yes | Yes | Yes | No: each host does it |
| Composable | Yes | Yes | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes: 16 bytes for each gap | Yes | No |
| Explicit | Yes | Yes: the next record tells the count held back | Yes | Partly |
| Portable | Yes | Yes: the clock of the library of the platform | Yes | Yes |
| Deterministic | Yes | Yes: the results and the counts do not hang on the time. Only the records do, and a record is no result | Yes | Yes |
| Control | No: no setting | Yes: `failure_gap`, with `BRIDGE_NONE` for each record | Yes | Yes |

## 7. Tailor

Option B is the base, and each choice names its need.

| Choice | Need |
| --- | --- |
| `failure_gap` of `bridge_config_t` is the gap in milliseconds. It takes the place of `pad4`, so the size of the struct does not change. | Control, Minimal |
| 0 is unset, and refused, as each other key of the world. `BRIDGE_NONE` writes a record for each failure. | Explicit |
| A host states the default of its deployment. Bridge-Host gives 1000 ms when its deployment does not state the key. | Control |
| Each system and observer has its own gap. Each fault of a module at a barrier has its own gap: the five wants of `left`, the barred destroys, and the attaches of a held id. | Explicit |
| The first record of a gap goes at once. The next record that goes ends with `. Held back since the last of these lines: <count>`. | Explicit |
| The clock is read only when a failure happens. | Fast |
| The counts of `max_system_failures`, and the record of the stop, see each failure, as before. | Explicit, Deterministic |

No field of a struct of the ABI moves, and the size of `bridge_config_t` stays, so `BRIDGE_HOST_ABI` stays 1.

The cases are in `tests/shared/cases/seam.toml`:

| Case | Claim | False variant |
| --- | --- | --- |
| `failure_gap-holds-back-the-lines-of-one-system` | A gap of an hour writes one record of 3 failures. | `failure_gap-none-says-each-failure` |
| `failure_gap-none-says-each-failure` | `BRIDGE_NONE` writes a record for each of 3 failures. | `failure_gap-holds-back-the-lines-of-one-system` |
| `failure_gap-the-next-line-counts-the-lines-held-back` | With a gap of a second, the record after the gap tells the 2 records held back. | `failure_gap-none-says-each-failure` |
| `config.failure_gap-unset-refused` | 0 is refused. | `config.table_keep-unset-refused` |
| `config.failure_gap-negative-refused` | -1 is refused. | `config.failure_gap-unset-refused` |

## 8. Conclusion

Option B, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | A host that must write each failure: it sets `failure_gap` to `BRIDGE_NONE`. |
| C | A deployment whose records must be the same on each run, beyond what `BRIDGE_NONE` gives. |
| D | A host whose sink must decide which records to keep by rules that a gap of time cannot give. |

The verdicts on the other parts of the references:

- A burst of records before the limit, as Linux: Out, by Minimal. One record in each gap is enough, since the next one tells the count.

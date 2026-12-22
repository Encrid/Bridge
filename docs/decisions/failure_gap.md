# The gap of the failure records

The question: how often does Bridge write the record of a failure that repeats?
State: decided on 2026-12-21, by the owner, and checked by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A system that fails writes `system '<system>' failed: <reason>` at once, at each run that fails.
A barrier that cannot apply a change of a module writes its record at once too, at each barrier.
A failure that repeats in each round then writes a record in each round, and floods the log of the host.

The perf round of Bridge-Unreal, on 2026-12-21, met a failed attach and read the doc as if Bridge logged a failure only at a stop.
The owner then decided this. Bridge logs each failed call when it happens, at most once a second for each module and call. The count stays for the stop.
A solution writes the first record of a failure at once, holds back the records that follow within a gap, and counts them.

## 1. The problem

- A failure that repeats in each round writes a record in each round: 60 records a second at 60 rounds a second.
- A host that writes each record to a file, or to a screen, pays for each one, in the round.
- A record held back must not hide the failure. The count of the failures stays, and the next record tells how many were held back.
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
| Bridge-Unreal, `FBridgeWorld::Warn`, in its file BridgeWorldRefusal.cpp | A warning of one place is written at most once a second, and the others are dropped. |
| Linux, `printk_ratelimit` and `pr_warn_ratelimited`: https://www.kernel.org/doc/html/latest/core-api/printk-basics.html | A burst of records in an interval, then the others are dropped. A later record tells how many were suppressed. |
| Unreal Engine, `FApp::SetCurrentTime` and `UEngineCustomTimeStep` | The engine, or a time step that the project gives, sets the time of a frame in place of the clock of the platform. |
| Unity, `Time.captureDeltaTime` and `PlayableDirector` with `DirectorUpdateMode.Manual` | The game steps the time of a frame or of a timeline, and the clock of the platform does not. |

What the references teach:

- A limit by time is the common form, and the next record tells how many were held back.
- A limit in the host, as in Bridge-Unreal, works for one host only. In the library, each host gets it with no work.
- An engine lets the game own its time, for a replay, a capture or a test. So a library inside it reads the time of the host.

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

The choices below take option B as their base, and name the need of each.

| Choice | Need |
| --- | --- |
| `failure_gap` of `bridge_config_t` is the gap in milliseconds. It takes the place of `pad4`, so the size of the struct does not change. | Control, Minimal |
| The clock is `clock` of `bridge_config_t`: the host gives the time, in the nanoseconds of `os_get_now`. A null `clock` reads `os_get_now`. The gap is `failure_gap` times 1000000 of its units. | Deterministic, Control |
| Bridge has one clock, `bridge_now`. The gap of the failures and the time of `bridge_profile` read it. No other code of Bridge reads time. | Explicit |
| The work limits count the units of the backend, and the timeouts of a module go to the backend, which keeps its own clock. The pool waits with `OS_FOREVER`. So none of these read the clock of Bridge. | Explicit |
| The clock of the host only rises or stays. A `clock_ud` with no `clock` is refused at `bridge_create`. | Explicit |
| A clock that goes back while the world runs cannot be refused. Bridge keeps its last time, and writes one record of it through a gap of its own: `docs/extern/bridge.h.md`, *The clock*. | Deterministic, Explicit |
| 0 is unset, and refused, as each other key of the world. With `BRIDGE_NONE`, no record is held: each one goes. | Explicit |
| A host states the default of its deployment. Bridge-Host gives 1000 ms when its deployment does not state the key. | Control |
| A system or an observer has a gap of its own. So does each kind of barrier fault of a module. These are the five wants of `left`, the barred destroys, and the attaches to an id never handed. | Explicit |
| The first record after a quiet gap goes at once. The record after a hold ends with the count of the held records: `docs/extern/bridge.h.md`, *Failures*. | Explicit |
| The clock is read only when a failure happens. | Fast |
| The counts of `max_system_failures`, and the record of the stop, see each failure, as before. | Explicit, Deterministic |
| A held record of a barrier fault adds its number of changes to the sum of its gap. The next record tells the sum, so no number is lost. | Explicit |
| A count still held is told when the module stops, at its discard, and so at an unload, a reload and `bridge_destroy`. | Explicit |

The fields of the ABI structs keep their places. `bridge_config_t` grows by `clock` and `clock_ud` at its end, to 208 bytes.
A host that sets neither gets the clock of the platform, as before. In the pre-release, `BRIDGE_HOST_ABI` stays 1.

The cases are in `tests/shared/cases/seam.toml`:

| Case | Claim | False variant |
| --- | --- | --- |
| `failure_gap-holds-back-the-lines-of-one-system` | A gap of an hour writes one record of 3 failures. | `failure_gap-none-says-each-failure` |
| `failure_gap-none-says-each-failure` | `BRIDGE_NONE` writes a record for each of 3 failures. | `failure_gap-holds-back-the-lines-of-one-system` |
| `failure_gap-the-next-line-counts-the-lines-held-back` | With a gap of a second, the host clock moves 1.2 seconds. The record after the gap tells the 2 records held back. | `failure_gap-a-line-short-of-the-gap-stays-held` |
| `failure_gap-a-line-short-of-the-gap-stays-held` | The same frames, with a host clock that moves 0.9 seconds, hold the next record back. | `failure_gap-the-next-line-counts-the-lines-held-back` |
| `failure_gap-a-stop-tells-the-lines-held-back` | A module that stops tells its 2 held records before the record of the stop. | `failure_gap-none-says-each-failure` |
| `failure_gap-a-held-line-keeps-the-number-of-its-changes` | The held records of barred destroys are told at the end with the sum of their changes. | `failure_gap-none-tells-each-barred-line` |
| `failure_gap-none-tells-each-barred-line` | `BRIDGE_NONE` tells each record of the barred destroys, and holds none back. | `failure_gap-a-held-line-keeps-the-number-of-its-changes` |
| `failure_gap-a-line-after-the-gap-adds-the-changes-held-back` | The host clock moves 1.2 seconds. The next record of a barred destroy tells its changes and the sum of the changes held back. | `failure_gap-a-barred-line-short-of-the-gap-stays-held` |
| `failure_gap-a-barred-line-short-of-the-gap-stays-held` | The same frames, with a host clock that moves 0.9 seconds, hold the barred record back to the end. | `failure_gap-a-line-after-the-gap-adds-the-changes-held-back` |
| `clock-null-reads-the-clock-of-the-platform` | With no clock of the host, a gap of 1 ms passes in a real wait of 50 ms. | `clock-null-with-a-long-gap-holds-the-next-line` |
| `clock-null-with-a-long-gap-holds-the-next-line` | The same wait with a gap of an hour holds the next record back. | `clock-null-reads-the-clock-of-the-platform` |
| `clock-a-clock-that-goes-back-keeps-the-last-time` | A host clock at 10, 5 and 4 seconds holds the failures, and tells that it went back. | `clock-a-clock-that-stays-says-nothing-of-it` |
| `clock-a-clock-that-stays-says-nothing-of-it` | A host clock that stays at 10 seconds writes no record of the clock. | `clock-a-clock-that-goes-back-keeps-the-last-time` |
| `config.clock_ud-with-no-clock-refused` | A `clock_ud` with no `clock` is refused. | `config.failure_gap-unset-refused` |
| `config.failure_gap-unset-refused` | 0 is refused. | `config.table_keep-unset-refused` |
| `config.failure_gap-negative-refused` | -1 is refused. | `config.failure_gap-unset-refused` |

## 8. Conclusion

Option B, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | A host that must write each failure: it sets `failure_gap` to `BRIDGE_NONE`. |
| C | A deployment whose records must be the same on each run, beyond what `BRIDGE_NONE` gives. |
| D | A host whose sink must decide which records to keep by rules that a gap of time cannot give. |

Verdicts for the rest of the references:

- A burst of records before the limit, as Linux: Out, by Minimal. One record in each gap is enough, since the next one tells the count.

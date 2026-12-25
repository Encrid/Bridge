# src/block/block_log_line.c

This file gives the host 1 record that a module wrote. `docs/intern/block/block_log.c.md` drains the ring.

## The levels

A level is a severity of syslog, by its number: `docs/extern/bridge.h.md`, *bridge_record_t*.
A module names five of them in `include/bridge_abi.h`, as `BRIDGE_LOG_ERR` and the others.
A host names the same five in `include/bridge.h`, as `BRIDGE_ERR` and the others.
Each header is whole without the other.
This file holds the two sets of names equal with static assertions, where the level of a module becomes the level of a host.

A module can write a byte above 7 in a line. `block_send_line` gives the sink `BRIDGE_LEVEL_MOST` in its place, and keeps the text. `block_drain` counts these lines, and names the first such level in a warning: `docs/intern/block/block_log.c.md`.

## A line handed to the sink

A module can write all of its private memory.
So the drain copies a record out of the ring before it reads it, and checks that the text lies in the scratch arena.
A text outside the scratch arena reaches the sink as a text of Bridge: `docs/extern/bridge_abi.h.md`, *The log line*.
The system is the system of the slot in the record, or the observer of the slot if `observer` is not 0.
A slot with no system or observer gives null.
`barriers`, `place`, `arg` and `level` go to the sink as they are.

## The cuts

A test build of Bridge can take out 1 part of a line: `docs/intern/bridge/bridge_cut.c.md`.
The cut `log_drain` reads no record from the ring. The cuts `log_identity`, `log_system`, `log_text`, `log_len`, `log_barriers`, `log_arg` and `log_level` each take out the field of their name.
The rule `log` of `tests/rules/rules_world_log.c` must then fail.

## Functions

| Function | Result |
| --- | --- |
| `get_writer` | Gives the name of the system, or of the observer, that wrote a record, by the slot in the record. Null if the module has none there. |
| `is_in_scratch` | True if the text of a record lies in the scratch arena of the module. |
| `note_fault` | Counts a broken line: a level above 7, keeping the first such level, or a text outside the scratch arena. |
| `put_numbers` | Copies `barriers`, `place`, `arg` and `level` of a record to the record of the sink, with a level above 7 as `BRIDGE_LEVEL_MOST`. |
| `block_send_line` | Hands the sink the record at `at` of the ring of a module, and notes a broken line in the faults. |

# src/block/block_log.c

This file drains the log ring of a module to the sink of the host.

## The log ring

The log is the library's, and not a module's: each module can fail, so each deployment needs the log.
A module writes a line as a record in one ring in its private memory.
The systems of a module run one after another, so the ring has one writer, and no line needs an atomic.
A line is no call: it costs stores.
The record is a `bridge_log_record_t` of 32 bytes, and the ring is an array of them.

The head and the tail are counters, and the number of lines dropped is a subtraction.
A counter goes from 2^32 - 1 to 0, and a line has its place at the counter modulo `ring_len`.
So `ring_len` is a power of 2: then 2^32 is a multiple of it, and no 2 lines in the ring get 1 place.
Bridge never sets the head of a living instance: a module can keep a copy of it over a barrier.

The text of a record is always an offset into the scratch arena of the module.
An offset means nothing without a memory, and the scratch arena is the one memory that a module writes and the library can read.
So the drain comes before the reset of the scratch arena, which both happen at the barrier.

The header of the private memory holds the `log_level` of the module.
The module does not write a line whose level is above it, so a line that is off costs a load and a branch.
A ring that is full drops lines: it never blocks, and the drain tells how many it dropped.
Where the records go after the sink is the host's business.

The record of the ring never leaves the library.
The sink gets a `bridge_record_t` with resolved values: the identity of the module, the name of the system, and a pointer to the text.

## The drain

1. Read `ring_head` in the header: the count of the records that the module ever wrote.
2. Hand the sink each record still in the ring, the oldest first: `docs/intern/block/block_log_line.c.md`. The ring holds `ring_len` records at most.
3. If the module wrote more than the ring holds, write a warning with how many lines were dropped.
4. Warn of the broken lines: the count with a bad level, the first bad level, and the count outside scratch.
5. Set the tail to the head, in the record of the module and in the header.
6. Set `scratch_used` to 0: the scratch arena is the module's again.
7. Set `settings` and `setting_count` to 0: the list of the settings was in the scratch arena: `docs/intern/module/module_given.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `block_drain` | Drains the ring of a module, warns of the dropped and the broken lines, and gives the scratch arena back. |

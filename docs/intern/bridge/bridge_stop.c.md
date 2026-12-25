# src/bridge/bridge_stop.c

This file stops a world for the loss of a module.
It also gives the stem of an identity, and a module pinned to another thread.

## A stopped world

The host owns the process, so Bridge cannot stop the program.
When a module that states `fail` in `on_error` is lost, Bridge stops the world: it refuses to go on.
A module is lost when its load fails, or when it is stopped at its failure budget.
It is lost too when its reload fails with no old instance to keep.

A stopped world refuses each `bridge_run_phase`, and each load, unload and reload that does not name the module that stopped it.
The record that tells the stop names the module, and `bridge_list_modules` shows the module stopped.
A world that has stopped stays stopped for its first reason.
`docs/intern/bridge/bridge_resume.c.md` tells what lets it run again.

## The stem of an identity

The stem is the identity without its version: what comes before its `@`, or all of it if it has no `@`.
The stem tells the modules apart.
So a load or a reload of another version of the module that stopped the world repairs the world too.
An unload names the whole identity of the loaded module, with its version.

## Functions

| Function | Result |
| --- | --- |
| `bridge_get_stem_length` | Gives the length of an identity without its version: the bytes before its `@`, or all of them. |
| `bridge_find_pinned` | Gives the first loaded module that is pinned to a thread other than the calling thread, or null. A module with a pinned system counts as pinned. |
| `bridge_stop` | Stops the world for the loss of a module that states `fail`, and keeps why and the stem of the module. Does nothing if the world has stopped already. |

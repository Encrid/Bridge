# src/module/module_shutdown.c

This file runs the `shutdown` of a module: of a loaded module, and of a new instance whose load or reload fails.

## The order at the end of a module

A module ends in one order, whatever ends it:

1. `block_show_last` writes its view.
2. Its `shutdown` runs.
3. Storage applies what it queued.
4. Its systems and its observers leave, and then its types, its ids and its share.
5. Its instance and its image go.

So in step 2, a query, the columns, the index of the entities and `holders` tell of the same rows. They are the rows of that moment.
The order holds for an unload, for the end of a world and for each reload. It holds for a stopped module too.

With `BACKEND_SIDE_BY_SIDE`, the new instance has taken the places of the systems before the old one ends.
Then step 1 matches the terms of each parked system aside: `docs/intern/storage/storage_matched.c.md`.
At a reload, step 5 comes before step 4, since the old record stays until the new one takes its place.

Between steps 3 and 4, an observer of the module can be told of the changes of its own `shutdown`.
It never runs for them: no barrier comes between these steps, and step 4 takes its triggers away.

## A loaded module

`module_shut_down` runs the `shutdown` of a module under its `shutdown_timeout`.
Before it, `block_show_last` writes the view of the module. The module that shut down before it can have moved the rows, at the end of a world or in a reload of a group.
A stopped module saw no barrier since its stop, and it shuts down too.

A `shutdown` that fails is said as an error, and the teardown continues.
Then storage applies what the module asked for, and nothing else: a holder that waits for room goes on to wait for a barrier.
After that, the log ring of the module is drained, since the ring goes with the module.
A module whose reload failed after its old instance went has no code left, so Bridge does not call it.

## A new instance that fails

`module_shut_down_new` runs the `shutdown` of a new instance when its load or its reload fails. The list of modules does not hold such an instance.
No barrier wrote its view, so `block_show_last` writes one with no row before the call: `docs/intern/storage/storage_publish.c.md`, *The view of an instance that no barrier saw*. Its systems leave after the call too.

It runs it only if the first call of the instance gave 0, and if the instance has a `shutdown`.
The record holds `shutdown` only from that point: `docs/intern/module/module_start.c.md`, *The exports*. Thus one test of `shutdown` tells both.
The call is the call of a loaded module: under the `shutdown_timeout` of its config, with the same error if it fails, which stops nothing.

Nothing that the instance queued is applied, also what its `shutdown` queued.
Storage applies only the queues of the modules in the list, and the queue of the instance goes with its record.
`module_shut_down_new` applies no queue of another module either. Thus it changes nothing in storage.
Then the log ring of the instance is drained, so each line that it wrote is said before the ring goes.

## Functions

| Function | Result |
| --- | --- |
| `call_shutdown` | Calls the `shutdown` of a module once, under its `shutdown_timeout`, with `ending` set for that time. Says a failure as an error. |
| `module_shut_down` | Shows a module its rows as they are now. Runs the `shutdown` of a module, ends the hold on the ids handed out, applies what it asked for, and drains what it said. |
| `module_shut_down_new` | Shows an empty world to a new instance whose first call gave 0. Runs the `shutdown` of it, if it has one, and drains what it said. Applies nothing. |

# src/module/module_start.c

This file starts a module: it makes the first call into the module, and checks what the module registered.
A load and a reload both start a module with it.

## The steps

`module_start` starts a module in these steps, and stops at the first failure:

1. Make the image, the private memory and the instance: `docs/intern/module/module_instance.c.md`.
2. Refuse too few spans for the owned ranges: `docs/intern/abi/abi_spans.c.md`.
3. Write the settings into the scratch arena: `docs/intern/module/module_given.c.md`.
4. Make the first call, `init` for a load or `reload` for a reload.
5. Find each export that Bridge calls, with `shutdown` first: *The exports*.
6. Refuse a loss that the config accepts and that was not made.

The first call is the one call in which a module can declare and register.
Each call of it that takes room of the spans checks that room: `docs/intern/abi/abi_spans.c.md`.
`init` runs under `init_timeout`, and `reload` under `reload_timeout`.
A start gives the settings to the first call, in the scratch arena. A load also writes them into the config component, after it builds the schedule: `docs/intern/bridge/bridge_load.c.md`, *The steps of a load*.

## The losses

A loss that the config accepts is a loss that the module makes.
So a name that nothing was lost under is refused, and a list does not stay in a config from one reload to the next.
A load loses nothing, so it states no loss.
What a loss is: `docs/intern/abi/abi_relay.c.md`, *What each change does*.

## The exports

Each export that Bridge calls is found once, at the start, and not at its first frame.
Each system and each observer is an export of its name.
`shutdown` and `reload` are found too: the three lifecycle exports are those of every module, and none is left out to mean something.
The backend sees whether an export has the shape that a call runs, and refuses one that does not: `docs/intern/abi/abi_define.c.md`, *The signatures*.

`shutdown` is found first, right after the first call gives 0, and before each later step that can fail.
Thus each failure that comes later in a load or a reload can run it: `docs/intern/module/module_shutdown.c.md`, *A new instance that fails*.
If the backend gives no `shutdown`, the start fails there, and no `shutdown` runs.

## Functions

| Function | Result |
| --- | --- |
| `call_first` | Makes the first call into a module, `init` or `reload`, the one call in which it can declare and register. Gives 1 with `err`. |
| `check_losses` | Refuses a loss that was accepted and not made. Gives 1 with `err`. |
| `find_exports` | Finds each export that Bridge calls: `shutdown` first, then each system, each observer and `reload`. Gives 1 with `err`. |
| `module_start` | Makes the image, the instance and the private memory, writes the settings, makes the first call, and finds the exports. Gives 0 if every export is there and the losses pass, and 1 with `err` if not. |

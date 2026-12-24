# src/config/config.c

This file writes the settings of a module into the component that its config names.

## The settings component

The settings that a host hands for a module are the initial value of a singleton component.
The module declares the struct in its schema header like any other, and declares it a singleton.
Bridge gives the component its value after `init`, by matching the keys of the settings to the names of its fields.
A key that the struct has no field for is refused by its name: a typo is not ignored.

The author names the component with the key `config` of the manifest, because only the author knows which struct holds the settings.
`docs/extern/bridge.h.md`, *The settings of a module*, gives the `config` of a module that has no settings component.
A `config` left null is unset and refused: an author who forgot it is told, and is not taken to mean none.
Settings handed to a module that states `none` are refused.
A `config` that `init` did not declare as a struct is refused by its name.

The component that `config` names must be a singleton, or the load is refused by its name.
It is one value on no entity, so there cannot be a second value.
A row on an entity cannot promise that, because a module that declared the component could attach it to another entity.
The module reads the value where it is, through its header, and the value goes by its `on_unload` when the module goes.
A component is the settings of one loaded module at a time.

After `init`, the component is the live state.
A change of a setting while the deployment runs is a write of the component, by a module that has the grant.
It is not a call and not a reload: the config gives the initial value, and the component holds the running state.

So a reload writes no setting again. This stays fixed, and is no key of the deployment: a second write would undo what the systems wrote.
The settings that are Bridge's own, for example a work limit or a log level, change by a reload.
To keep a changed setting across a restart, a native module writes a file, and the host reads it back. Bridge never sees it.

## The steps

`config_seed` runs once for a load, after the schedule accepts the load: `docs/intern/bridge/bridge_load.c.md`, *The steps of a load*.
Only the last step writes into storage and into the heap. Thus a refusal of a setting leaves both as they were.
With no room in `[budget] references` for the component, the last step writes nothing.
With no room in the heap for the texts, the last step frees the blocks it took. The load is refused, and an older value of the singleton comes back: `docs/intern/storage/storage_single.c.md`.

The steps:

1. If `config` is `BRIDGE_NO_CONFIG`, stop: the module read its settings in `init`, and no component takes them.
2. Find the component among the types that `init` declared.
3. Refuse it if it is not a struct, not a singleton, or already the settings of another module.
4. Count the room of the text of the settings: `docs/intern/config/config_room.c.md`.
5. Write each setting into one value, in order, and stop at the first refusal. Each text goes after the value.
6. If no setting is refused, give the singleton that value, and its texts to the heap. Then record the component as the settings of the module.

The checks of each setting alone ran before the module existed: `docs/intern/module/module_check_given.c.md`.

The reason of a refusal goes into the error of the load.
`docs/extern/bridge.h.md`, *The settings of a module*, tells what a reload does with the settings.

## Functions

| Function | Result |
| --- | --- |
| `check_taken` | Refuses a config component that is already the settings of another module: it is one value, so it is one module's. |
| `find_config` | Finds the component that the config of the module names, among what its `init` declared. It must be a struct and a singleton that is no other module's settings. |
| `give_row` | Gives the singleton the value of the settings and its texts. Refuses, with a reason, if the budget has no room for its texts or its references. |
| `seed_all` | Writes each setting into one value of the config component, and its texts after the value. When no setting was refused, gives the singleton that value and its texts. Refuses, with a reason, if there is no memory for the value. |
| `config_seed` | Checks the settings of a module, and writes them into the component that its config names. Gives 0, or 1 with `err`. |

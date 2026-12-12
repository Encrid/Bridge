# src/abi/abi_on_clone.c

This file checks the `on_clone` that a declaration states: it is set, and the declarers of a type agree on it.

## What a declaration states

`on_clone` states whether `clone` copies the component: `docs/extern/bridge_abi.h.md`, *bridge_on_clone*.
`abi_check_on_clone` refuses each value but `BRIDGE_ON_CLONE_COPY` and `BRIDGE_ON_CLONE_SKIP`, so zero too.
A singleton may state either item, since it is on no entity, and no clone reaches it.

## One on_clone for each type

The set of the types that a clone leaves out is one for the world: `docs/intern/storage/storage_inside.h.md`, *A husk*.
Thus `abi_check_same_on_clone` refuses a declaration whose `on_clone` differs from the type's.
`abi_replace_type` calls it after `abi_check_same_on_destroy`: `docs/intern/abi/abi_replace.c.md`, *The steps*.
A reload of the one declarer is refused as well, as for `on_destroy`.
A new value needs a component of a new name.

## Constants

| Constant | Value |
| --- | --- |
| `ON_CLONE_NAMES` | The names of the items of `enum bridge_on_clone`, indexed by value, for the refusal. Index 0 is the empty text. It is `static`, for this file alone. |

## Functions

| Function | Result |
| --- | --- |
| `abi_check_on_clone` | Refuses an `on_clone` that is no item of the enum. 1 with a refusal. |
| `abi_check_same_on_clone` | Refuses a declaration that states another `on_clone` than its type `c`. The refusal names the two items. 1 with a refusal. |

# src/abi/abi_policy.c

This file checks the grant, the policy at unload and the storage layout that a declaration states. It also keeps the policy of a declared type.
`abi_check_stated` calls it after the kind is checked: `docs/intern/abi/abi_stated.c.md`, *What a declaration states*.

## The checks

- A name in the namespace of some other module is refused when neither grant lists it: `docs/intern/abi/abi_names.c.md`, *Whose a component is*.
- `on_unload` must be a value of `enum bridge_on_unload`, and 0 is none: `docs/intern/module/module_types.c.md`, *The policies at unload*.
- `storage` must be a value of `enum bridge_storage`, and 0 is none.

## Functions

| Function | Result |
| --- | --- |
| `check_grant` | Refuses a name of another namespace that no grant names. 1 with a refusal. |
| `abi_hold_declared` | Makes the module a declarer of the type at slot `i`: keeps its policy, and counts the declarer. It also tells storage what a husk and a clone keep. |
| `abi_check_policy` | Refuses a declaration with no grant, or with an unset or unknown policy or storage layout. 1 with a refusal. |

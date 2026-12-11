# src/abi/abi_term.c

This file checks a term of a system or an observer.

## A term

A term is a `bridge_term_t` of three things: the slot that `declare` gave, the access, and the operator.
The operator says whether the term must match, `BRIDGE_AND`, must not, `BRIDGE_NOT`, or may, `BRIDGE_OPTIONAL`.
`BRIDGE_CHANGED` must match as `BRIDGE_AND`, and filters the tables by their changed columns at each run.
`BRIDGE_OR` makes the term a member of a group: `docs/intern/abi/abi_group.c.md`.
The terms are an array of structs and not a string, so Bridge has no parser for a query.
The access is read or write, and the scheduler reads it to know what may run at once.

## What a query may not ask for

A term is one declared type.
A group of `BRIDGE_OR` is the only way to say "this type or that one". There is no term for "any type".
The component that such a term matched would change from table to table.
But a module reads a field through an accessor that has its type at the build.

These terms are refused, each naming the term:

- A term of a slot that the module never declared.
- A term whose access or operator is unset, or is not one there is.
- A term of `BRIDGE_CHANGED` of an observer, or while `track_changes` is off.
- A term that writes a component that the module may not write.
- A term that writes a component with a field of clear or cascade. Only an attach changes it: `docs/decisions/entity_references.md`.
- A term of a system that selects by what a system does not walk.

A term of a singleton or of a direct-indexed component is stated optional, and is reached from the row.
A singleton is on no entity, and is read where it is.
A direct-indexed component is reached by the id of the entity.
A term of a sparse set passes here. `docs/intern/abi/abi_sparse.c.md` picks the one that leads.

An observer walks nothing, so the rules of what a system walks do not apply to it.
If the call in progress has a refusal already, `abi_check_term` refuses the term.

## Functions

| Function | Result |
| --- | --- |
| `check_values` | Refuses a term whose access or operator is unset, or is not one there is, and a term of `BRIDGE_CHANGED` that cannot be. |
| `check_walked` | Refuses a term of a system that selects by what a system does not walk. |
| `abi_check_term` | Refuses a term that asks for what a query may not. 1 with a refusal. |

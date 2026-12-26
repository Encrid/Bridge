# src/reload/reload_lead.c

This file moves the members of a group that only found a type after those that declared it.
`docs/intern/reload/reload_order.c.md` gives the order before it.

## The types that a member found

A type can change only if no new instance holds it as it was: `docs/intern/abi/abi_replace.c.md`.
A new instance that finds the type in its `reload` holds it from then on. So the instance that changes it must start first.

A `find` in a phase gives a type of a module that was loaded later. In the order of the loads alone, the finder starts first, and no list could then change the type.
What the old instances hold tells who found a type and who declared it: the policy of a found slot is 0.

## The order

Each step takes the first member that found no type of a member that is left.
If each member that is left found such a type, 2 of them wait for each other, and the first one starts.
The members come in the order of their loads, so the result is the same for each list of the host.

A new version can also find a type that its old version did not. Nothing tells of that before the start, so such a group can be refused.

## Functions

| Function | Result |
| --- | --- |
| `waits_for` | Whether a module holds a type that it did not declare, and that another one declared. |
| `waits` | Whether a member waits for one of the members that are left. |
| `reload_lead` | Puts each member after those that declared a type that it found. |

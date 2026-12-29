# src/reload/reload_lead.c

This file moves the members of a group that only found a type after those that declared it.
`docs/intern/reload/reload_order.c.md` gives the order before it.

## The types that a member found

A type can change only if no new instance holds it as it was: `docs/intern/abi/abi_replace.c.md`.
A new instance that finds the type in its `reload` holds it from then on. So the instance that changes it must start first.

A `find` in a phase gives a type of a module that was loaded later. In the order of the loads alone, the finder starts first, and no list could then change the type.
What the old instances hold tells who found a type and who declared it: the policy of a found slot is 0.

A type can also have a field of a type that another member declares. If that type changes, the one with the field is laid out again, and it needs the new layout then.
So a member that declares such a type, and not the type of the field, waits in the same way.

The field can be deeper, below a type that no module declares any more. The new version of the member can state that type again, and then needs the new layout too.
So `reload_reach` follows the fields of each type of a member down, level by level. Each type gets its `level` once, so the steps are at most as many as the types.

## The order

Each step takes the first member that waits for no member that is left.
If each member that is left waits, some of them wait for each other, and the first one that is left starts.
The members come in the order of their loads, so the result is the same for each list of the host.

A new version can also find a type that its old version did not. Nothing tells of that before the start, so such a group can be refused.

## Functions

| Function | Result |
| --- | --- |
| `reach` | Gives the next level to each type that a type of one level has a field of. Tells if there was one. |
| `reload_reach` | Goes down from the types of level 1, for at most `levels` steps, and gives each type below them its level. |
| `waits_for` | Whether a module has a type that another one must declare first. |
| `waits` | Whether a member waits for one of the members that are left. Its own types have level 1. |
| `reload_lead` | Puts each member after those that declared a type that it found. |

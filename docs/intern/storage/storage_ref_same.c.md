# src/storage/storage_ref_same.c

This file tells if the entries of a holder still match its fields, so that a barrier can keep them.

## Why

A barrier settles each entity that it changed, whatever type changed: `docs/intern/storage/storage_ref_settle.c.md`.
A write of a field of kind keep, or of a type with no reference, thus changed nothing of the index.
To take and add the same entries again stamps each of them, and a delta then sends them: `docs/intern/storage/storage_image_ref_parts.c.md`.
So the first pass keeps the entries when they still match.

## The match

A type has one entry for each target that its fields name: `storage_add_ref` adds no second entry for the same holder, type and target.
So 2 fields of one type that name one target give one entry.

The entries match when each entry is the only one with its type and target.
The holder must also have a field of that type that names that target.
Count the targets that the fields of each type name, without the fields that are 0.
That count must equal the count of the entries.

A destroyed holder never matches. `storage_settle_refs` asks only for a holder that has an entry.
An image can hold 2 entries with one type and one target. Such a holder does not match either, so the next barrier that settles it mends them.

## No check of life

The match does not check that each field names a live entity. The count check covers it:

- At the barrier of a death, `settle_target` removes each entry that names the dead entity, whatever the holder.
  It also clears the field or dooms the holder. So no entry names a dead entity when a later barrier settles a holder.
- A target that dies in the same barrier is in the list of changed entities too. So is each entity that a cascade dooms in a later loop of that barrier.
  When the first pass keeps a holder before it reaches the dead target, `settle_target` still removes the kept entry later.
- `refill_all` runs after `storage_settle_refs`. So an index of a dead entity comes back with a new generation only after the settle.
  A field of an old generation thus never matches an entry of the new one.
- So a field that names a dead entity has no entry. Its target counts in the fields but not in the entries, and the match fails. The second pass then clears the field or dooms the holder.

The rule case `storage_refs_same-keeps-the-entries-of-a-full-rebuild-by-rule` writes fields that name dead entities, and destroys targets of holders that no edit touches. It passes its 200 seeds with and without a check of life.

## Functions

| Function | Result |
| --- | --- |
| `count_fields` | Counts the fields of a type of the holder that name a target. |
| `count_entries` | Counts the entries of the holder with a type and a target. |
| `count_type` | Counts the targets that the fields of a type name, without 0, each target once. |
| `count_wanted` | Sums `count_type` over each carried type that holds references. |
| `storage_refs_same` | Tells if the entries of the holder match its fields. |

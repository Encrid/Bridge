# src/storage/storage_image_refs.c

This file writes the references, the section 7 of an image: `docs/intern/storage/storage_image.h.md`.

## The section

It holds `ref_high`, `ref_free`, `ref_used` and a zero, then each entry of the pool from 1 to `ref_high`, free entries too.
An entry puts its target, its holder, its type and its three links, in 32 bytes.
Then come `by_target` and `by_holder` up to `high`: the head of the list of each entity.
Since each new entry goes first in its list, the image keeps the pool as it is.
A world with no reference puts four zeros.
In a delta, the fourth number is 1 when the section holds parts: `docs/intern/storage/storage_image_ref_parts.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `storage_image_ref` | Puts one entry of the pool. |
| `storage_image_refs` | Puts the section 7. |

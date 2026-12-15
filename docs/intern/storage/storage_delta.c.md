# src/storage/storage_delta.c

This file applies an image of either kind: `storage_apply_any`, which `docs/intern/bridge/bridge_apply.c.md` calls.
A full image goes to `storage_apply_image`: `docs/intern/storage/storage_restore.c.md`.

## A delta

A delta has a header of 48 bytes: `docs/intern/storage/storage_image.h.md`, *A delta*.
The apply checks the header first, then takes an image of the world: the base.
The base must be the state that the last apply left. So the world must follow an apply, at the tick that the delta names.
The hash of the sections of the base must equal `follows_sum`, the hash after that apply: `docs/intern/storage/storage_image_world.c.md`.

Then the join counts the whole image, allocates it, and writes it: `docs/intern/storage/storage_merge.c.md`.
The header of the whole image is the header of the delta, with the kind `IMAGE_FULL` and its own length.
The apply frees the base, then applies the whole image with each check of a full image.

## A refusal

The join writes only into its own memory, so a refusal before the last apply changes nothing in the world.
The last apply refuses as a full apply does, so the world keeps its state then too.
Each refusal of the join gives one line in `why`, which holds 256 bytes.

## Functions

| Function | Result |
| --- | --- |
| `is_follow` | Checks the pad of the header, the tick, and the hash of the base. |
| `merge` | Writes the header and joins the sections, or only counts them with a null `full`. Gives the length. |
| `take_merged` | Takes the base, checks it, and gives the whole image in memory of its own. Null after a refusal. |
| `apply_delta` | Checks the header, joins, and applies the whole image. Gives 0 or 1. |
| `storage_apply_any` | Applies a delta or a full image by the kind in its header. Gives 0 or 1. |

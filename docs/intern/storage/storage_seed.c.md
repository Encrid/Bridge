# src/storage/storage_seed.c

This file reads a seed from the manifest of an image: `docs/extern/bridge.h.md`, *bridge_seed_image*.

## The seed

A seed copies the body of the section 1, so it needs no buffer of the host after the call.
For each type, it keeps its name, its storage id and its slot. The names point into the copy.
A storage id must be below `[budget] types`. `type_room` is rounded up to 64, so an id below it can still be past the budget.

A new seed drops the seed before it. An image that is refused leaves the seed before it as it was.

## Functions

| Function | Result |
| --- | --- |
| `read_name` | Reads a name and its pad, and gives its bytes. |
| `read_kind` | Reads one type into a seed. |
| `read_seeds` | Skips the modules and reads each type. |
| `take_text` | Checks the header and the head of the section 1, copies its body and reads it. |
| `storage_seed_image` | Takes a new seed with `take_text`, and frees the one before it. If the image is refused, puts the one before it back. Gives 0 or 1. |

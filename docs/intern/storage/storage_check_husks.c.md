# src/storage/storage_check_husks.c

This file checks what each husk of an image carries, for `docs/intern/storage/storage_check_world.c.md`.

A husk carries 1 component or more that a destroy keeps, and nothing else: `docs/extern/bridge_abi.h.md`, *A husk*.
Only a detach ends a husk. So one with no component would stay for good, and its index would be lost.

## Functions

| Function | Result |
| --- | --- |
| `is_husk_fit` | Tells if one husk keeps that rule. |
| `storage_check_husks` | Checks each husk. |

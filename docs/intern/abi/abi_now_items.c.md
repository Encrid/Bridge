# src/abi/abi_now_items.c

This file gives the forms of `clone`, `resize` and `send` for the instance.
Each form calls the entry, and then `abi_apply_now`: `docs/intern/abi/abi_now.c.md`, *The apply of a call*.

## Functions

| Function | Result |
| --- | --- |
| `abi_clone_now` | `abi_clone`, then `abi_apply_now`. The result of `abi_clone` stays. |
| `abi_resize_now` | `abi_resize`, then `abi_apply_now`. |
| `abi_send_now` | `abi_send`, then `abi_apply_now`. |

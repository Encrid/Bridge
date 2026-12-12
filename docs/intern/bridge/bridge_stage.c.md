# src/bridge/bridge_stage.c

This file stages a value of a host edit in the scratch arena of the module, as if the module had written it.

## The form

The host gives the value, then the items of its lists, with each `at` counted from the start of the value.
The stage copies all of it, then adds the offset of the scratch arena to each `at` that is not 0.
Thus the attach of the module reads the items where a module would have put them.

## Functions

| Function | Result |
| --- | --- |
| `count_staged` | The bytes of the value and of the items of its lists. |
| `move_heads` | Turns each `at` of the staged value into an offset of the scratch arena. |
| `bridge_stage_value` | Copies the value and its items into the scratch arena. 1 with a refusal. |
| `bridge_send_edit` | Refuses an id that is not 0, stages the value, and calls `abi_send`. 1 with a refusal. |

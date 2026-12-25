# src/bridge/bridge_ticks.c

A stamp is old after 2^30 ticks, and no test can run that many barriers. An image can carry a far tick, but the marks of the rows are in no image.
So a test build lets a test set how far each step moves the tick, and a world gets old in some barriers.

Outside `BRIDGE_TEST_BUILD`, `BRIDGE_TICKS()` is the number 1 and this file holds no function.
A step divides `AGE_STEP`, else the tick can jump over a multiple of it.

## Functions

| Function | Result |
| --- | --- |
| `get_step` | Where the step is. |
| `bridge_ticks_step` | The step. It is 1 when the program begins. |
| `bridge_ticks_set` | Sets the step for each world of the program. |

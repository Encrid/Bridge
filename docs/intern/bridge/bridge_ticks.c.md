# src/bridge/bridge_ticks.c

A stamp is old after 2^30 ticks, and no test can run that many barriers. An image can carry a far tick, but the marks of the rows are in no image.
So a test build lets a test set how far each step moves the tick, and a world gets old in some barriers.

The count `published` of a module has 32 bits, and no test can run the 2^32 publishes that bring it to its end.
So a test build also lets a test set how far each publish moves it. That step is odd, else the count comes back to an old number too early.

Outside `BRIDGE_TEST_BUILD`, `BRIDGE_TICKS()` and `BRIDGE_PUBLISHES()` are the number 1, and this file holds no function.
A step of the tick divides `AGE_STEP`, else the tick can jump over a multiple of it.

## Functions

| Function | Result |
| --- | --- |
| `get_step` | Where the step of the tick is, or the one of the count `published`. |
| `bridge_ticks_step` | The step. It is 1 when the program begins. |
| `bridge_ticks_set` | Sets the step for each world of the program. |
| `bridge_publishes_step` | The step of the count `published`. It is 1 when the program begins. |
| `bridge_publishes_set` | Sets that step for each module of the program. |

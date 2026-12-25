# src/bridge/bridge_work.c

`BRIDGE_WORK()` counts one step of a loop whose length comes from bytes that nobody checked, such as those of a save.
A test compares the count with the bytes that it gave. So it sees work that grows as a square, and it measures no time.

Outside `BRIDGE_TEST_BUILD`, the macro is empty and this file holds no function. So the build that ships counts nothing.
The count is atomic and relaxed, since the callers of a world can parse at the same time.

## Functions

| Function | Result |
| --- | --- |
| `get_steps` | Where the count is. |
| `bridge_work` | Adds one step. |
| `bridge_work_done` | The steps since the program began. |

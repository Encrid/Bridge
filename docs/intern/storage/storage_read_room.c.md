# src/storage/storage_read_room.c

This file refuses an image for which Bridge has no memory, for the files that read the sections: `docs/intern/storage/storage_read.h.md`.

The world gets room for each list of an image that is longer than its own. When the operating system gives no memory for that room, the image itself is good.
So the reason names the memory, and no check of the image: the host can apply the same image again.

## Functions

| Function | Result |
| --- | --- |
| `image_check_room` | False with the reason `why` when `ok` is false, for a room that got no memory. |

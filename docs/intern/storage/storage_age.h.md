# src/storage/storage_age.h

This header has the step that `docs/intern/storage/storage_age.c.md` and `docs/intern/storage/storage_age_marks.c.md` share.

## Functions

| Function | Result |
| --- | --- |
| `age_list` | Moves up each stamp of a list that is too old. Does nothing for a list that is null. |
| `storage_age_marks` | Moves up the ticks of the marks: `docs/intern/storage/storage_age_marks.c.md`. |

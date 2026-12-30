# src/storage/storage_delta.h

This file states the state of the join of a delta and the image of the world: `docs/intern/storage/storage_delta.c.md`.

## The join

A `delta_merge_t` reads two streams and writes one.
`d` reads the delta, which Bridge cannot trust. `b` reads the image that the world takes of itself, the base.
`o` writes the whole image that the join gives. It counts with no `at`, and copies with one.

The world wrote the base, so the join refuses only for a fault of `d`.
A position in `b` comes from the base or from a check against it. So no position moves a read of the base past its end.
A count of `d` can: when `d` has more shares than the base, that read gives null, and the join refuses `d`.

| Field | Content |
| --- | --- |
| `r` | The storage of the world. It gives the size and the kind of each type of a column. |
| `cur` | Where the next page of the delta starts, in the section 3. |
| `base` | Where the section 3 of the base starts. |
| `high` | The `high` of the delta in the section 3, and the last table in the section 5. |
| `had` | The `high` of the base. |
| `top` | The `high` of the delta, kept for the section 6. |
| `left` | The pages of the delta not yet joined, or the tables of the base not yet passed. |
| `rows` | The rows of the table that the join reads now. |
| `was` | The rows of that table in the base, for a part. |
| `runs` | The count of the runs of the column that the join reads now, for a part. |

It also states the two checks of a delta, `docs/intern/storage/storage_delta_check.c.md`, and a function of the join for each section.
A `bit_runs_t` reads the runs of a toggle a second time, for its bits: `docs/intern/storage/storage_merge_bits.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `delta_at` | Gives `n` bytes at a place of a stream, or null with a refusal when the bytes pass its end. The place is never past the end. |
| `delta_peek` | Gives the next number of 32 bits of the base without a read. The caller knows that the base holds it. |
| `delta_copy` | Copies the next `n` bytes of a stream to the output. |

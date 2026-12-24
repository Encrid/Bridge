# src/storage/storage_merge.c

This file joins the sections of a delta and of the base in order: `docs/intern/storage/storage_delta.h.md`.

## The sections

Both streams hold the 11 sections in one order, each with its head.
The section 3, the index, joins by its pages: `docs/intern/storage/storage_merge_index.c.md`.
The section 5, the rows, joins by its tables: `docs/intern/storage/storage_merge_rows.c.md`.
The section 6, the cells, joins by its slots: `docs/intern/storage/storage_merge_cells.c.md`.
The section 7, the references, joins by its runs and its pages: `docs/intern/storage/storage_merge_refs.c.md`.
The section 8, the space, joins by its blocks and its runs: `docs/intern/storage/storage_merge_space.c.md`.

The section 9, the modules, joins by its modules: `docs/intern/storage/storage_merge_modules.c.md`.
Each other section of the delta is whole, so the join copies it.

The head of a section in the output needs the length of its body before the body.
So the join runs each section twice: once on copies of the streams to count, then once to write.
A refusal in the count goes to the stream of the delta, and stops the join. A read of the base never fails: `docs/intern/storage/storage_delta.h.md`, *The join*.

After a section, the delta must hold no byte past what the join read. After the last section, it must end.

## Functions

| Function | Result |
| --- | --- |
| `merge_body` | Joins the body of section `k`, or copies it. |
| `merge_counted` | Counts the body, then puts the head, the body and its pad. |
| `open_section` | Reads the head of section `k` and ends the stream at its body. |
| `close_section` | Moves the stream past the body and its pad, and gives the stream its end back. |
| `storage_merge_sections` | Joins each section in order. Then the delta must end. |

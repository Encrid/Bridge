# src/storage/storage_restore.c

This file applies an image to a world: `storage_apply_image`, which `docs/intern/bridge/bridge_apply.c.md` calls.

## The passes

The first pass checks the header and reads each section with no write.
Each count, offset and length must fit both the image and the world. The sums are in 64 bits.
Only room can grow in this pass: the gaps of a region, the shares of a module and the marks of a queue.
The hash of the shape must equal the hash of the world. This comes just after the manifest, since the shape decides the layout of the other sections.

Before the second pass, the apply takes an image of the world into a copy.
The second pass reads the sections again and writes them. It also checks what one section tells about another.
Then `storage_rebuild` builds what storage derives from the state, and `storage_check_world` checks the result.
At last, `storage_seek_left` lets the next barrier look for the holders that a shortage left: `docs/intern/storage/storage_ref_again.c.md`, *After an image*.

## A refusal

A refusal in the first pass writes nothing.
A refusal in the second pass, or in the check of the world, applies the copy again and rebuilds.
The apply of the copy asks for no memory, because the first pass only grew room.
The peaks of the messages, the references and the regions go back to their values before the write.
So after a refusal, the world has the same checksum and the same peaks as before.
The reason goes into `why`, which holds 256 bytes.

## Functions

| Function | Result |
| --- | --- |
| `read_section` | Reads the head of a section, calls its reader inside its body, and checks that the reader used all of the body. |
| `check_shape` | Compares the hash of the shape. |
| `read_all` | Reads all sections in one pass, compares the shape after the first, and checks that no byte follows the last. |
| `write_all` | Runs the pass that writes, rebuilds and checks. After a refusal, it applies the copy of the world again. |
| `storage_apply_image` | Applies an image, or refuses it with the reason in `why`. Gives 0 or 1. |

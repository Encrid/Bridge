# src/storage/storage_restore.c

This file applies an image to a world: `storage_apply_image`, which `docs/intern/bridge/bridge_apply.c.md` calls.

## The passes

The first pass checks the header and reads each section with no write.
Each count, offset and length must fit both the image and the world. The sums are in 64 bits.
Only room can grow in this pass: the gaps of a region, the shares of a module and the marks of a queue.
Then the hash of the shape must equal the hash of the world.

Before the second pass, the apply takes an image of the world into a copy.
The second pass reads the sections again and writes them. It also checks what one section tells about another.
Then `storage_rebuild` builds what storage derives from the state, and `storage_check_world` checks the result.

## A refusal

A refusal in the first pass writes nothing, and gives `STORAGE_REFUSED`.
A refusal in the second pass, or in the check of the world, applies the copy again and rebuilds. It gives `STORAGE_WROTE_BACK`.

The apply of the copy asks for no memory, because the first pass only grew room.
The peaks of the messages, the references and the regions go back to their values before the write.
So after a refusal, the world has the same checksum and the same peaks as before.
The reason goes into `why`, which holds 256 bytes.

## Functions

| Function | Result |
| --- | --- |
| `read_section` | Reads the head of a section, calls its reader inside its body, and checks that the reader used all of the body. |
| `read_all` | Reads all sections in one pass, and checks that no byte follows the last. |
| `check_all` | Runs the pass that checks, then compares the hash of the shape. |
| `write_all` | Runs the pass that writes, rebuilds and checks. After a refusal, it applies the copy of the world again. |
| `storage_apply_image` | Applies an image, or refuses it with the reason in `why`. Gives an item of `enum storage_applied`: `docs/intern/storage/storage.h.md`. |

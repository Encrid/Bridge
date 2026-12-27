# src/hash.h

This header gives 2 hashes of a run of bytes.

`hash_fnv1a` makes the fingerprint of a type, which an image holds: `docs/intern/abi/abi_stated.c.md`, *The fingerprint*. So its value never changes.
`hash_words` finds a change in a check of `validate`: `docs/intern/storage/storage_validate.c.md`. Its value never leaves the process, so it can take 8 bytes at a time.

## The words

Each step of `hash_words` takes a word into the hash and multiplies the hash by an odd number.
Then it puts the high half of the hash on its low half.
Each of these can be undone, so 2 hashes stay different when the same word follows. Thus a change of 1 word always changes the result.

Without the last part of the step, the top bit of a word would move only the top bit of the hash. Then a change of sign in 2 words could give the same hash.
The last word takes the bytes that are left, so no read goes past `len`.

## Functions

| Function | Result |
| --- | --- |
| `hash_fnv1a` | FNV-1a over `len` bytes, 64 bits. Equal bytes hash equal on every platform. |
| `hash_words` | A hash of `len` bytes, 64 bits, for a check in 1 process. |

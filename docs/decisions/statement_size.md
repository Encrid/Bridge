# The size of a statement

The question: how does Bridge refuse a module that writes a statement of an older layout, instead of misreading it?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A module hands each of `declare`, `add_system`, `observe`, `describe` and `find` a struct in its scratch arena.
Bridge reads as many bytes as its own `bridge_abi.h` states. The struct tells nothing of the layout that the module was built with.
`BRIDGE_ABI` stays 1 while the seam is not complete, so the fields grow under one number.

Any module built before a field was added meets this. `bridge_system_statement_t` went from 40 to 48 bytes, by `idle` and `run`.
A solution refuses each struct of another layout, with a reason that names it, before Bridge reads a field of it.

## 1. The problem

- A module built against the 40-byte statement writes 40 bytes. Bridge reads 48, and takes `idle` and `run` from whatever follows in the scratch arena.
- The size of the header guards the backend only: a backend refuses a header of another size. The header did not change, and a module never checks it.
- A native backend of v0.12.0 refuses the new entry `queued` in `define_func`, so it never runs a module against this Bridge. A module built with its SDK can still run on a newer backend.

## 2. What is written

```text
docs/extern/bridge_abi.h.md, *The size of the header*
  "A field that BRIDGE_ABI 1 adds grows the header and keeps BRIDGE_ABI at 1, while the seam is not complete."
docs/extern/bridge_backend.h.md, *define_func*
  "define_func defines an import that a module can make, and the function that answers it."
docs/contributing/needs.md, *Explicit*
```

## 3. References

These sources were read on 2026-12-11.

| Reference | What it does |
| --- | --- |
| Win32 `cbSize`: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-wndclassexa | The caller writes the size of the struct in its first field, and the callee refuses a size it does not know. |
| Vulkan `sType`: https://registry.khronos.org/vulkan/specs/latest/html/vkspec.html | Each struct that a call gets begins with a field that names its layout. |
| SDL `SDL_INIT_INTERFACE`: https://wiki.libsdl.org/SDL3/SDL_INIT_INTERFACE | An interface struct begins with its version, which is its size, and the callee checks it. |

What the references teach:

- The field comes first, so it sits at one place in each layout, old and new.
- The callee checks it before it reads another field.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: no check | Nothing to write. | An old module is misread, and fails with a wrong reason, or runs wrong. | An old module is misread, with no reason. |
| B. Grow the header at each change of a statement | The backends refuse at once. | A module never reads the header size, so it is not refused. | The backends refuse an old header, and an old module is still misread. |
| C. `BRIDGE_ABI` goes to 2 | One number for all. | The seam is not complete, and the number would move at each field. | One number for all, which moves at each field while the seam is open. |
| D. `struct_size` as the first field of each struct that an entry gets, checked first | Refuses the module that wrote the struct, with a reason that names the sizes. | Four bytes in each struct, and one more argument in each statement. | Each entry refuses an old struct, with both sizes in its reason. |

## 5. Overlap

- Each entry already copies its struct out of the scratch arena with one call, and checks what it read.
- Each old struct begins with the scratch offset of a name. Such an offset lies past the header, so it never equals the size of a struct.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Yes | Yes | Yes | Yes: one compare for each call of an entry, and the entries are not on the hot path |
| Future-proof | No | Partly | Partly | Yes: each later field moves the size |
| Explicit | No | Partly | Yes | Yes: the reason gives both sizes |
| Minimal | Yes | No | Yes | Yes |
| Deterministic | No: a misread depends on the bytes that follow | Yes | Yes | Yes |
| Control | No | Partly | No | Yes |

## 7. Tailor

| Choice | Need |
| --- | --- |
| `struct_size` is the first field of `bridge_declaration_t`, `bridge_system_statement_t`, `bridge_observer_statement_t` and `bridge_lookup_t`. | Explicit |
| The entry checks it first, and refuses another value: `<entry>: its statement has <size> bytes, and this Bridge reads <bytes>`. | Explicit, Deterministic |
| An old module writes the offset of a name there, and is refused. A lookup by index reads no name, so only a value that equals the size by chance would pass. | Future-proof |
| `describe` writes `struct_size` in the declaration that it gives, as the module would. | Minimal |
| A change of `bridge_term_t` also adds a field to each statement that holds terms, so their sizes move with it. | Future-proof |

The structs grow by 4 bytes each. `BRIDGE_ABI` keeps the value 1.

| Backend | What it needs |
| --- | --- |
| BB-Native | `struct_size` as the first value of each statement that its SDK macros build. |
| BB-Wasm | The same in its SDK. |
| Bridge-Host | Nothing: the host API takes no statement. |

## 8. Conclusion

Option D, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: it misreads. |
| B | A layout that a backend reads, as the header is. |
| C | The seam is complete, and `BRIDGE_ABI` moves to 2. |

`sType` of Vulkan names a layout, not a size: Out. A new field comes only at the end, so a size orders the layouts with no table of names. It comes back if a struct must take a field in its middle, or two layouts share one size.

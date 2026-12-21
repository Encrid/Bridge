# One release of mosl

The question: may the binaries of one process link different releases of mosl, the os layer?
State: decided on 2026-12-15, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

Bridge, BB-Native, BB-Wasm and the host of Bridge-Unreal each link `os.a` of mosl into their own binary.
One game process loads all four. Up to Bridge v0.18.0, they pinned mosl v0.6.3, v0.7.0, v0.6.3 and v0.8.0.
mosl built `os.a` without `-fvisibility=hidden`. So on Linux and macOS, each shared library that linked it exported each function of the layer that it held.
Any host that loads Bridge and a backend meets this, and the next release of mosl that changes a function makes it a fault.

## 1. The problem

- The released `bridge.so` exported 17 functions of the layer, `bridge_native.so` 31, and `bridge_wasm.so` 18. Each `.dylib` exported the same names.
- The backends also exported their own inner functions, as `native_*` and `scan_*`, beside their stated entries.
- The DLLs of Windows exported none of them, since a DLL exports only what it marks.
- On Linux, a loader binds a call to the first definition in its scope of lookup. A library in the global scope wins over the copy of the caller.
- A host that links Bridge at build time, or opens it with `RTLD_GLOBAL`, puts it in that scope. A backend opened later then calls the copy of Bridge.
- Up to mosl v0.9.0, each release only added functions, so each shared function had the same code in each copy. A change of one would make such a call run code of another release.
- No copy of the layer holds state that another copy needs. It has no thread pool, no TLS key, no `atexit` and no allocator.

## 2. What is written

```text
docs/extern/bridge_export.h.md, *BRIDGE_API*
  "BRIDGE_API comes before each function that the shared library exports"
docs/extern/bridge_backend.h.md
  "BACKEND_EXPORT exports a function from the library"
docs/contributing/needs.md, *The needs*
  "The parts meet only through stated contracts, such as components and the C ABI."
```

## 3. References

| Reference | What it does |
| --- | --- |
| GCC, Visibility: https://gcc.gnu.org/wiki/Visibility | Advises `-fvisibility=hidden` for each shared library, and a mark on each entry of its API. |
| Ulrich Drepper, How To Write Shared Libraries, 1.5: https://www.akkadia.org/drepper/dsohowto.pdf | Tells the scope of lookup of the loader of ELF, and how a definition in the global scope interposes. |
| Microsoft, Exporting from a DLL: https://learn.microsoft.com/en-us/cpp/build/exporting-from-a-dll | A DLL exports only the names that `__declspec(dllexport)` or a `.def` file states. |
| Apple, `ld` and the two-level namespace: https://developer.apple.com/library/archive/documentation/DeveloperTools/Conceptual/MachOTopics/1-Articles/executing_files.html | A Mach-O image binds each of its own calls inside the image. It still exports each external name. |

What the references teach:

- Each platform can keep a static library private to its binary. On ELF and Mach-O, it takes hidden visibility.
- A binary that exports only its API cannot bind to the copy of another binary, and no other binary can bind to its copy.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. Keep the pins as they are, and state the rule that mosl only adds | No release. | The exports stay. A host that puts Bridge in the global scope binds the backends to its copy. The rule holds only while each release only adds. | A process that works by a rule, with a leak that the next change of a function turns into a fault. |
| B. Pin one release in each part, and keep the exports | One copy of the code in each binary. | The exports stay, and any later difference in the pins brings the fault back. | One release now, with the same leak. |
| C. Hide the layer in `os.a`, and hide the inner functions of each part | Each binary exports only its API. No copy binds to another. | A release of mosl and of each part. | Binaries that cannot bind to each other, whatever release of mosl each one links. |
| D. C, and pin one release in each part | As C, and the same code of the layer in each binary. | As C, and each part takes the new pin at once. | Binaries that cannot bind to each other, all on the same release. |

## 5. Overlap

- Bridge already compiles its own sources with `{hidden}`, and `BRIDGE_API` marks its entries.
- `BACKEND_EXPORT` already marks each entry of a backend, with `visibility("default")` beside `dllexport`.
- The libraries of the test modules already take `{hidden}`.

Thus option D adds a flag to the archive of mosl and to each backend, and no new mark.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Modular | No: one binary can bind to another | No | Yes | Yes |
| Explicit | Partly: a rule, not a check | Partly | Yes: a check of the exports | Yes |
| Portable | No: the fault is on Linux and macOS only | No | Yes | Yes |
| Future-proof | No: a change of a function breaks it | No | Yes | Yes |
| Minimal | Yes | Yes | Yes | Yes |
| Deterministic | Partly: the binding depends on the host | Partly | Yes | Yes |
| Fast | Yes: the exports change no round | Yes | Yes | Yes |
| Scalable | Yes: the exports change no round | Yes | Yes | Yes |
| Composable | No: a part in the global scope changes the calls of another part | No | Yes | Yes |
| Extensible | Partly: mosl may only add functions | Partly | Yes | Yes |
| Control | Yes: no setting changes | Yes | Yes | Yes |

## 7. Tailor

Option D is the base. Each choice states its need.

| Choice | Need |
| --- | --- |
| mosl v0.9.1 builds `os.a` with `-fvisibility=hidden`. A case of mosl checks that a shared library that links it exports no function of the layer. | Modular, Explicit |
| Bridge v0.18.1, BB-Native v0.18.1 and BB-Wasm v0.20.1 pin mosl v0.9.1. Bridge-Host and Bridge-Unreal pin it too. | Deterministic |
| Each backend compiles its own sources with `{hidden}`, so only `BACKEND_EXPORT` exports. | Modular |
| Each part states its exports in a list. In Bridge, it is `tests/shared/exports.toml`. A case reads the exports of the built library on each target, and claims that they equal the list. | Explicit, Portable |
| A second case claims that the list is each function that the mark of the part names. | Explicit |

Each binary keeps its own copy of the layer. Two copies in a process cost only their code.

## 8. Conclusion

Option D, with the choices of *7. Tailor*.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: it keeps the exports, and fails Modular. |
| B | Never alone: it keeps the exports, and fails Future-proof. D gives it with the exports hidden. |
| C | A part that must stay on an older release of mosl for a reason of its own. Then the hidden exports keep it apart. |

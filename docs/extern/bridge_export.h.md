# include/bridge_export.h

`include/bridge_export.h` gives `BRIDGE_API`, the mark of each function that the libraries of Bridge export.
`include/bridge.h` and `include/bridge_backend.h` include it, so 1 macro marks the functions of the 2 headers.

## BRIDGE_API

`BRIDGE_API` comes before each function that the shared library exports:

| Build | `BRIDGE_API` |
| --- | --- |
| The library, on Windows | `[[gnu::dllexport]]` |
| The library, on Linux and macOS | `[[gnu::visibility("default")]]` |
| A host, a backend or a test | Nothing |

Each other name of the library is hidden, and so is each function of `os.a` of mosl.
`tests/shared/exports.toml` lists the exports. A case reads the built shared library, and claims that its exports are that list.

A Mach-O image binds each of its own calls inside the image, but it still exports each external name. So mosl hides its functions on macOS too.
Thus no binary of a process binds to the copy of mosl or of Bridge in another binary.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A rule that each release of mosl only adds, with the exports kept | A host that puts Bridge in the global scope binds a backend to its copy. The rule holds only while each release only adds: Modular, Explicit. | None: the hidden exports give it with no rule. |
| One release of mosl in each part, with the exports kept | A later difference in the pins brings the same binding back: Modular, Future-proof. | None: the hidden exports give it with one release. |
| A part that stays on an older release of mosl | Each part pins the same release, so each binary runs the same code of the layer: Deterministic. | A part must stay on an older release for a reason of its own. The hidden exports then keep it apart. |

`docs/extern/bridge.h.md`, *The library*, tells which build defines `BRIDGE_BUILDING`.
`BACKEND_EXPORT` of `include/bridge_backend.h` is a different mark: a backend writes it before each of the 19 entries that its own library exports. With `BACKEND_COPY`, it also writes it before `instance_copy`.

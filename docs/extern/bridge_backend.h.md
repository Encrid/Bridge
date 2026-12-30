# include/bridge_backend.h

`include/bridge_backend.h` is the backend seam: what Bridge asks of a backend, the library that runs modules.
Only Bridge, a backend and the tests of a backend compile it.
It also gives `backend_open` and `backend_close`, so that the test of a backend opens its library as Bridge does: *backend_open*.

## The library

A backend is a shared library that exports the 19 functions of `backend_api_t`, by their names.
`BACKEND_ENTRY_NAMES(X)` gives the names, in the order of the fields of `backend_api_t`: it calls the macro `X` with each name, as a string.
`BACKEND_ENTRY_TEXT(name)` gives a name and a comma, so `{ BACKEND_ENTRY_NAMES(BACKEND_ENTRY_TEXT) }` makes an array of the names in 1 source.
The header gives the list as a macro, and not as an array. A header gives a value to no global variable: `docs/contributing/coding_style.md`, *H1 - The contents of a header*.
`BACKEND_ENTRY_COUNT` is how many there are: 19.

`BACKEND_EXPORT` exports a function from the library: a backend in C writes it before each of the 19 functions. A backend that states `BACKEND_COPY` also writes it before `instance_copy`.

`bridge_create` opens the library that the deployment names, and finds each entry by its name: `docs/extern/bridge.h.md`, *bridge_backend_t*.
A library that lacks an entry is not a backend, and `bridge_create` refuses the world.
`instance_copy` is the one entry outside the 19. A backend exports it only when it states `BACKEND_COPY`: *instance_copy*.
The structs follow the rules of the host seam: `docs/extern/bridge.h.md`, *The layouts*.
A backend is a work based on Bridge, since it compiles with this header: `readme.md`, *License*.

The backend owns five kinds of handle, and Bridge never reads into them:

| Type | Handle |
| --- | --- |
| `backend_t` | The backend that `backend_create` made. |
| `backend_memory_t` | A memory that the backend adopted. |
| `backend_module_t` | The image of a module: compiled bytes, or an opened library. |
| `backend_instance_t` | An instance of an image: what runs. |
| `backend_func_t` | A function of an instance that `call` runs. |

## BACKEND_ABI

`BACKEND_ABI` is the number of the backend seam: the version of its layouts and its entries.
The number is 1.
`backend_get_abi` gives the number that the backend was built against.
Bridge calls `backend_get_abi` first, and refuses a library that gives another number, before it asks for another entry.
The number follows the rule of `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.

## backend_open

`backend_open(path, api, err)` opens the library of a backend at `path`, and fills `api` with its 19 entries, in the order of `BACKEND_ENTRY_NAMES`.
`bridge_create` opens each backend of the deployment with it. The test of a backend calls it too, so its library meets the same checks.

1. It opens the library. If the library does not open, it refuses it.
2. It finds `backend_get_abi`, and calls it. If the number is not `BACKEND_ABI`, it refuses the library, and asks for no other entry.
3. It finds each other entry by its name. If one is missing, it refuses the library.

It gives the library, or null when it refuses. Then `err` holds why, the library is closed, and `api` is not whole.
These are the texts of `err`:

- `cannot open backend library '<path>'`
- `backend library '<path>' has no entry '<entry>'`
- `backend library '<path>' is of backend ABI <number>, and this is <number>`

## backend_close

`backend_close(lib)` closes a library that `backend_open` gave. After it, no entry of `api` can be called.
`bridge_destroy` closes each backend with it, unless it keeps the library in the process: `docs/extern/bridge.h.md`, *bridge_destroy*.

## backend_err_t

`backend_err_t` is why an entry failed: a text of at most 255 bytes, and a zero after it, in `text`.
The caller owns it: Bridge gives one to each entry that can fail, and the backend writes the text into it.
Bridge puts the text into a record for the host: `docs/extern/bridge.h.md`, *Messages*.

## backend_create

`backend_create` starts the backend with its settings, `count` of them, and gives the backend.
It gives null, and writes `err`, if the backend cannot start.
`backend_destroy` destroys the backend `b`.
Bridge calls it after it destroyed each instance and image of the backend, and released each memory.

A setting of a backend is a `backend_setting_t`, with a value of one of five kinds:

| Field | Content |
| --- | --- |
| `key` | The name of the setting. |
| `kind` | The kind of its value: an item of `enum backend_setting_kind`. |
| `pad` | 7 bytes of padding. |
| `v` | The value: a `backend_value_t`. |

| `kind` | Field of `v` | Value |
| --- | --- | --- |
| `BACKEND_BOOL` | `b` | A `bool`. |
| `BACKEND_INT` | `i` | An `int64_t`. |
| `BACKEND_FLOAT` | `f` | A `double`. |
| `BACKEND_STRING` | `s` | A text that ends with a zero. |
| `BACKEND_LIST` | `l` | A `backend_setting_list_t`: `item`, the kind of each item, `count`, and `items`, the values. |

A backend that takes no list refuses it as a value of the wrong kind.
`backend_setting_list_t` is the type of `struct backend_setting_list`.

The settings are the own settings of the backend, for example a folder for a cache. Bridge gives them unread.
Refuse a key that the backend does not know, by its name: a key that nobody reads is a fault that nobody finds.
`backend_setting_t` has the shape of `bridge_setting_t` of the host seam: `docs/extern/bridge.h.md`, *Settings*.
Each seam header is whole without the other. Bridge asserts that the two have one shape, where it copies one to the other.

## backend_capability

`backend_get_capabilities` gives what the backend can do: a mask of items of `enum backend_capability`.
Each capability is a promise. State only what the backend keeps.

| Item | Promise | The key that demands it |
| --- | --- | --- |
| `BACKEND_WORK_LIMIT` | The backend counts the work of an invocation, and stops it at its limit. | `work_limit` |
| `BACKEND_TIMEOUT` | The backend stops a call at its timeout. | A timeout |
| `BACKEND_MEMORY_LIMIT` | The backend keeps the own memory of a module under a ceiling. | `memory_limit` |
| `BACKEND_ELEMENT_LIMIT` | The backend keeps the elements of the reference tables of a module under a ceiling. | `element_limit` |
| `BACKEND_RELOAD` | A reload can replace a module while the world runs. | `hot_reload` |
| `BACKEND_SIDE_BY_SIDE` | Two instances of one module can exist at one time. | A `split` above 1 |
| `BACKEND_UNLOAD` | Bridge can take the library out of the process after `backend_destroy`. | None. |
| `BACKEND_COPY` | The library exports `instance_copy`. | A `split` above 1 |

If the backend does not state a capability that the config of a module demands, a load refuses the module: `docs/extern/bridge.h.md`, *The limits*.
`BACKEND_SIDE_BY_SIDE` decides the order of the calls in a reload: `docs/extern/bridge.h.md`, *bridge_reload*.
With it, the new instance runs its `reload` first. Then the old instance runs its `shutdown`, and Bridge destroys it and its image.
In a list, each new instance starts before the first old one ends.
Without it, the old instance ends before Bridge makes the new image.

A backend that brought a runtime with threads of its own into the process does not state `BACKEND_UNLOAD`.
Bridge reads the capabilities and the shape of a backend once, after `backend_create`.

## Memory

`memory_get_shape` tells what the backend needs of a block of memory that it maps.
It writes three numbers, and 0 for each one that it does not need:

| Parameter | Content |
| --- | --- |
| `reservation` | How many bytes of address space, from the start of the block, are reserved for the block. |
| `guard` | How many bytes after the reservation have nothing mapped into them. |
| `granule` | The length of the block is a whole number of `granule` bytes. |

A `granule` that is not 0 is a power of two, of at most 1073741824 bytes.
A `reservation` and a `guard` each have at most 4611686018427387904 bytes, 2 to the power 62.
Bridge refuses a backend that states more, and the world with it.

Bridge reserves the length of a block or `reservation`, the larger of the two, and `guard` after it.
Each backend maps the shared memory, thus it has the largest `reservation` and `guard`, and a length that is a whole number of each `granule`.
The private memory of a module has the shape that the backend of the module needs.

`memory_adopt` makes `len` bytes at `ptr`, which Bridge owns, a memory that the modules of the backend can address.
For the private memory of a module, `len` is the least whole number of `granule` that holds the regions of the module.

The backend takes no bytes for the memory: the bytes stay Bridge's. It can make a handle of its own for them, for example a memory of its engine.
It gives the handle, or null with `err` when it cannot make one.
A backend that refuses the shared memory refuses the world. A backend that refuses a private memory fails the load of its module.

`memory_release` gives the handle back, and frees nothing of the block.
Bridge calls it after it destroyed the last instance that it gave the memory to.

`backend_memory_import_t` tells which memory answers which import of a module:

| Field | Content |
| --- | --- |
| `ns` | The namespace of the import: `bridge`. |
| `field` | The name of the import: `shared` or `private`. |
| `memory` | The adopted memory that answers the import. |

## module_compile

`module_compile` makes the image of a module from a `backend_source_t`: for example, it compiles bytes or opens a library.
It gives the image, or null with `err`.

| Field | Content |
| --- | --- |
| `bytes` | The image of the module, as the host gave it: `docs/extern/bridge.h.md`, *bridge_artifact_t*. |
| `len` | How many bytes `bytes` holds. |
| `path` | The path of the module, or null. |
| `demands` | The capabilities that the config of the module demands: a mask of items of `enum backend_capability`. |
| `pad` | 4 bytes of padding. |

Bridge gives the bytes and the path of the host unread. A backend uses the one that it needs.
A backend that needs one of them, and gets null, refuses the module and writes why.
A backend can leave out a guarantee that nobody demands, for example the count of a work limit.
A backend can enforce more than `demands`, and never less.

`module_list_imports` gives how many imports the image makes, and fills at most `max` items of `out`.
Each item is a `backend_import_t`.
Bridge reads each import, to know which memories to give to `instance_create`.
It calls `module_list_imports` two times. The first call has a `max` of 0 and a null `out`, and gives the count.
The second call has room for that count of items.

| Field | Content |
| --- | --- |
| `ns` | The namespace of the import. A zero does not follow it. |
| `ns_len` | How many bytes `ns` has. |
| `field` | The name of the import. A zero does not follow it. |
| `field_len` | How many bytes `field` has. |
| `kind` | What the import is: an item of `enum backend_import_kind`. |
| `pad` | 7 bytes of padding. |

| Item | The import is |
| --- | --- |
| `BACKEND_IMPORT_FUNC` | A function. |
| `BACKEND_IMPORT_MEMORY` | A memory. |
| `BACKEND_IMPORT_OTHER` | Another thing. |

`module_destroy` destroys an image. Bridge calls it after it destroyed each instance of the image.

## Instances

`instance_create` makes an instance of the image `m`: the unit that runs.
It gets the memories that the module imports, `count` items of `backend_memory_import_t`, and gives the instance, or null with `err`.
An instance is of the backend of its image. Bridge calls an instance from one thread at a time.

Bridge writes the header of the private memory before the call. `instance_create` refuses a `size` of the header that the backend does not know: `docs/extern/bridge_abi.h.md`, *The size of the header*.
`instance_destroy` destroys an instance.

| Entry | What it sets |
| --- | --- |
| `instance_set_work_limit` | The work that the next invocation can do, in `units` of the backend. |
| `instance_set_timeout` | The timeout of the next call only, in `nanos` of real time. |
| `instance_set_memory_limit` | The ceiling of the own memory of the module, in `bytes`. |
| `instance_set_element_limit` | The ceiling of the elements of the reference tables of the module, in `elements`. |

Bridge sets the work limit before each invocation of a system, since what is left of a limit only goes down.
Bridge sets the timeout before each call of `init`, `reload` and `shutdown`. The backend converts it to the unit of its clock.
Bridge sets the memory limit and the element limit one time, after it made the instance.
Bridge calls each of the four only for a limit above zero, and only on a backend with the capability.

## instance_copy

`backend_copy_fn_t` is the shape of `instance_copy`: `int instance_copy(backend_instance_t *to, const backend_instance_t *from, backend_err_t *err)`.
It is not a field of `backend_api_t`, so a backend of v0.16.0 still opens.
Bridge looks for the entry only when the backend states `BACKEND_COPY`. If the entry is missing, `bridge_create` refuses the world with one line.

`instance_copy` makes the own state of `to` equal to that of `from`. Both are instances of one image, and neither runs during the copy.
The own state is the memory of the module and its mutable globals. The memories that Bridge hands out are not part of it.

A backend whose instances share their globals, as one native library does, copies nothing and gives 0.
A backend copies the part of the own state that it can reach, and its document states what it cannot reach. For example, BB-Wasm copies only a memory and a mutable global that the module exports.
A backend grows the memory of `to` when the memory of `from` is larger.
It gives 0, or a value that is not 0 with `err`.
Bridge uses the copy for the workers of a split system.

BB-Native copies nothing: the `self` of its `bridge_native_self.h` is `thread_local`, so each slice calls through the api of its own instance.
A case of BB-Native runs a split system of 2 slices, and fails when `self` is a plain global.

## define_func

`define_func` defines an import that a module can make, and the function that answers it: a `backend_entry_t`.
It gives 0, or a value that is not 0, with `err`.

| Field | Content |
| --- | --- |
| `ns` | The namespace of the import. |
| `field` | The name of the import. |
| `fn` | The function that answers the import: a `backend_fn_t`. |
| `ud` | The pointer that the backend gives to `fn` at each call. |
| `sig` | The signature of the function: a `backend_sig_t`. |

Bridge defines the thirteen entries of the module seam, in the namespace `bridge`: `docs/extern/bridge_abi.h.md`, *bridge_entries_t*.
Bridge defines each import before it asks for the first export.
Bridge states the signature of each import. The backend checks the shape of each export.

| Field | Content |
| --- | --- |
| `params` | The types of the parameters, `param_count` of them. |
| `param_count` | How many parameters the function has. |
| `pad0` | 4 bytes of padding. |
| `results` | The types of the results, `result_count` of them. |
| `result_count` | How many results the function has. |
| `pad1` | 4 bytes of padding. |

| Item | Type |
| --- | --- |
| `BACKEND_I32` | An integer of 32 bits. |
| `BACKEND_I64` | An integer of 64 bits. |

No entry takes or gives a float.
The backend calls `fn` with `ud`, the parameters in `args`, and room for the results in `results`: each value in 64 bits.
`fn` gives 0, or a value that is not 0: then the call that reached it must not go on.
A backend that can stop the module stops it there. Another backend lets the call return, and Bridge fails the invocation then.

## instance_get_func

`instance_get_func` gives a function that `call` can run: an export of the instance, by its `name`.
The export takes nothing, and gives an `int32_t` status.
It gives null, with `err`, if there is no export of that name, or if the backend sees that the export has another shape.
At each load and reload, Bridge asks for `init` or `reload`, then for `shutdown`, for each system and observer, and for `reload`.
A backend that cannot see the type of an export checks nothing.

`call` runs a function. It gives 0 if the function returned, and then `status` is what the function gave.
It gives a value that is not 0, with `err`, if the function did not return.
For example, the function met its timeout or its work limit, or read out of its memory. The process goes on.
Bridge treats a call that did not return as it treats a status that is not 0: `docs/extern/bridge_abi.h.md`, *The exports*.

## The order of the calls

| When | Bridge calls |
| --- | --- |
| `bridge_create` | `backend_get_abi`, `backend_create`, `backend_get_capabilities`, `memory_get_shape`, then `memory_adopt` of the shared memory. |
| A load | `module_compile`, `memory_adopt` of the private memory, `module_list_imports` 2 times, `instance_create`, and `define_func` 11 times, once for each entry. |
| A load, then | `instance_set_memory_limit`, `instance_set_element_limit`, `instance_get_func` of `init`, `instance_set_timeout`, `call` of `init`, then `instance_get_func` of each export. |
| A load that fails after `init` gave 0 | The calls of an unload. `instance_set_timeout` and `call` of `shutdown` come only if Bridge found `shutdown`. |
| A phase | `instance_set_work_limit` and `call` of each system. |
| An unload | `instance_set_timeout`, `call` of `shutdown`, `instance_destroy`, `module_destroy` and `memory_release`. |
| `bridge_destroy` | The `shutdown` of each module, the destruction of each module, `memory_release` of the shared memory, then `backend_destroy`. |

A reload calls as a load does for the new instance, with `reload` in place of `init`.
For the old instance, it calls as an unload does.

## Messages

`bridge_create` writes one of these reasons when a library is not a backend.
The record is `backend '<backend>': <reason>`: `docs/extern/bridge.h.md`, *The deployment*.
Angle brackets mark a part that changes: `docs/extern/bridge.h.md`, *Messages*.

- `backend library '<path>' has no entry '<entry>'`
- `backend library '<path>' is of backend ABI <number>, and this is <number>`

Bridge puts each text that a backend writes in `err` into a record of its own, after the name of the backend or the module.

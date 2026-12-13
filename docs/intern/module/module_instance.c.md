# src/module/module_instance.c

This file compiles the image of a module and makes its instance.
A module gets the memories that it imports, and no other.

## The steps

`module_make_instance` makes a module ready to call, in these steps:

1. Compile the image from the bytes and the path of the artifact, with the demands of the config.
2. Reserve the private memory: `docs/intern/module/module_call.c.md`, *The private memory*.
3. Write the header with `block_write_header`, and refuse the module if the entity index is outside the block.
4. Find the memories that the image imports: *The memories a module imports*.
5. Make the instance with those memories.
6. Define the eight imports of the ABI: `docs/intern/abi/abi_define.c.md`, *The signatures*.
7. Set `memory_limit` and `element_limit` on the instance, each if it is above 0.

Steps 2 to 7 are `module_make_own`, since a worker of a split system takes them too, with the image of the module.

The demands tell the backend which guarantees the config asks for.
A guarantee can cost something at each instruction, and a backend need not compile in a guarantee that the module declined.

## The memories a module imports

Bridge owns the memory of a module, and the backend only makes it addressable: `docs/intern/block/block_create.c.md`, *The adoption*.

Not every module imports both memories.
So Bridge reads the imports of the image, and does not hand over memories that nobody asked for, which would make the link fail.
An import of a memory gets one of the two memories there are:

| Namespace | Name | Memory |
| --- | --- | --- |
| `BRIDGE_NAMESPACE`, `bridge` | `BRIDGE_SHARED`, `shared` | The shared block, as the backend of the module sees it. |
| `BRIDGE_NAMESPACE`, `bridge` | `BRIDGE_PRIVATE`, `private` | The private memory of the module. |

Any other import gets nothing from this file.
Bridge hands at most two memories, and they can be anywhere in the list of the imports.

So Bridge reads each import, with the two calls of `docs/extern/bridge_backend.h.md`, *module_compile*.
The second call has room for the count and one item more, so that the size is never 0.
Bridge reads as many items as the first call counted. An item that the backend did not fill stays zero, and is no memory.
It frees the room before it makes the instance.
Without memory for the room, the load fails: `docs/extern/bridge.h.md`, *A load that failed*.

## Functions

| Function | Result |
| --- | --- |
| `is_text` | Gives whether `len` bytes at `at` are the text `text`. |
| `lend_memory` | Writes the memory that an import asks for, if it is one of the two there are. Gives how many it wrote. |
| `create_instance` | Reads each import of the image, and makes the instance with the memories that it imports. Gives the instance, or null with `err`. |
| `module_make_own` | Reserves the private memory of a module or a worker, and makes its instance with the memories it imports and the ABI. Gives 1 with `err`. |
| `module_make_instance` | Compiles the image of a module, then calls `module_make_own`. Gives 1 with `err`. |

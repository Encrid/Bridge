# Id ranges

The question: how do two peers, or a world and its save, give one entity the same id?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. The owner asked for ranges of ids that the deployment reserves.

## 0. Where it sits

Each module holds a block of ids, and a barrier fills it again from one free list.
Thus the id of an entity depends on the order of each spawn and each destroy of the world.
A client of the net cannot make its copy of an entity at the id that the server gave it.
A save that loads gives each entity a new id, and remaps each reference.
A solution splits the ids into ranges, which the deployment states, and lets the host place an entity at an id of a range.
It matters now: it adds a struct and a field to `bridge_config_t`, and two functions to the host seam.

## 1. The problem

- An index of the free list can come back to any module. No index is kept out of the spawns of the modules.
- The host can only take ids from the block of a module: `bridge_spawn`. It cannot ask for one id.
- A client that spawns its own entities, such as a particle, takes the indices that the server gives to its entities.
- An id at a chosen index needs that index free, out of each block, and out of the free list.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge.h.md, *bridge_spawn*
  "bridge_spawn gives the host entity ids out of the block that a barrier set aside for a module."
docs/extern/bridge_abi.h.md, *bridge_entity_t*
  "A new entity can take the index of a destroyed one, with another generation. Thus the old id names nothing."
docs/extern/bridge.h.md, *Writing the world*
  "A tool of the host writes the world between two phases: a save that loads, an editor, or the net that applies a frame."
docs/decisions/entity_references.md, *7. Tailor*
  "Bridge gives no remap. describe gives the kind and the offset of each field, and a save or a load remaps from them."
```

## 3. References

The research of 2026-12-10 read each source at the place given. The row of the builtin ids of flecs was read on 2026-12-21.

| Reference | A range | An id at a chosen place | What runs out |
| --- | --- | --- | --- |
| flecs v4.2, the manual of entities, the parts on ranges and manual ids: https://www.flecs.dev/flecs/md_docs_2EntitiesComponents.html | `ecs_entity_range_new(min, max)`, then `ecs_entity_range_set`. Each range recycles its own ids. | `ecs_make_alive(id)`, and `ecs_set_version` for the generation | The active range: an assert |
| flecs v4.2, the manual of entities, the part Creation: https://www.flecs.dev/flecs/EntitiesComponents.html | The low ids: "Flecs creates a bunch of builtin entities, and reserves some of the id space for components" | - | - |
| EnTT v4.0.0, the manual of the registry: https://raw.githubusercontent.com/skypjack/entt/master/docs/md/entity.md | `start_from(id)` keeps each index below `id` out of `create` | `create(hint)` | - |
| Bevy 0.20, `World::spawn_at`: https://docs.rs/bevy/latest/bevy/ecs/world/struct.World.html | None | `spawn_at`. An index that the allocator did not give out can panic later. | - |
| Unity Netcode for Entities, `Runtime/Snapshot/GhostComponent.cs` | None | None: `GhostInstance.ghostId` maps a net id to a local entity | - |
| Unreal Mass, the API of `FMassNetworkID` in `MassCommon` | None | None: a net id of its own | - |

What the references teach:

- flecs and EnTT keep a range of indices out of the allocator, and let the program place an id in it.
- Bevy places an id anywhere, and warns that the allocator can give it out again.
- Unity and Mass map a net id to a local entity. Each reference field of a frame needs that map then.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: a map of the net id to the local id, in the host | No change. | A find for each reference of each frame. A save remaps each reference. | Each project keeps its own map, and pays a find for each reference. |
| B. Ranges in the deployment. A range names the module whose spawns fill from it, or none. The host places an id in a range, or takes the lowest free one. | One id on each peer, with no map. The spawns of a module never reach another range. | A bit for each index, and two functions. | A peer, a save and a replay name one entity by one id. |
| C. As B, with an active range that the host switches, as flecs does | No module name in the deployment. | A state that each spawn reads. A system of another module spawns into the wrong range. | Ids agree only while each spawn reads the right state. |
| D. A place at any index, as Bevy does | No setting. | The free list must give up any index. A module can take the index before the host places it. | A host places any id, but a module can take the index first. |

## 5. Overlap

- A barrier already fills the block of each module from one function: `storage_reserve`.
- `bridge_spawn` already hands a held id to the host, and `bridge_write` attaches to it.
- The order pairs of the deployment already name a module by its identity without the version.

Thus option B adds a bit array of the ranges, a pick of the lowest free bit, and the place of one id.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a find for each reference | Yes: a bit for a destroy, a scan of words for a spawn | Yes | No: a find in the free list |
| Scalable | Partly | Yes | Yes | No |
| Future-proof | Partly | Yes | Partly | Partly |
| Modular | Yes | Yes: a module does not know its range | No: one switch for each module | Yes |
| Composable | No: each project has its map | Yes | Partly | No: a module takes a placed index |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes: a struct and two functions | Partly | Yes |
| Explicit | Partly | Yes: the deployment states each range | No: a hidden state | No |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes: the lowest free index first | Partly | No |
| Control | Partly | Yes | Partly | No |

## 7. Tailor

Option B is the base. The rows give each fork, the choice of Bridge, and the need behind it.

| Fork | Decision | Need |
| --- | --- | --- |
| The struct | `bridge_range_t`: `module`, `first` and `count`. `bridge_config_t` gets `ranges` and `range_count`. | Minimal |
| Where | Indices `first` to `first + count - 1`. Each lies from 1 to `[budget] entities` minus 1. Two ranges share no index. | Explicit |
| A module | `module` is an identity without the version, as in an order pair. Its spawns fill from the range, and from no other place. | Modular |
| No module | A null `module` keeps the range for the host alone. | Explicit |
| One range | A module is named by one range at most, since its block fills from one place. | Explicit |
| The rest | The other indices form the common space. A module that no range names spawns there, as today. | Composable |
| The pick | A spawn in a range takes its lowest free index. A destroy gives the index back to its range. | Deterministic |
| The generation | A new index has the generation 1. A destroy adds 1, as in the common space. | Explicit |
| At an id | `bridge_spawn_at` makes each id of a list alive, with its generation. Its index lies in a range, free, and out of each block. | Explicit |
| In a range | `bridge_spawn_in` takes the lowest free ids of one range. | Composable |
| Both | They write the whole list, or nothing with a record. They take no module, since a spawn needs no grant. | Explicit |
| The start | `bridge_create` writes each index below the end of the last range. The free indices of the common space go into its free list. | Fast |
| A reload | The new version has the same identity without the version, so it keeps the range. | Modular |
| The usage | `bridge_usage` counts the free indices of the ranges as free. | Explicit |

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | Two bit arrays of `[budget] entities` bits, when a range is stated: the indices of the ranges, and the free ones. A bit test at each destroy. |
| BB-Native, BB-Wasm | Nothing: the module seam does not change. |
| Bridge-Host | `[[ranges]]` of the deployment file. A save and the net place their ids with `bridge_spawn_at`. |

### The versions

`BRIDGE_HOST_ABI` keeps 1 while the host seam is open: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.
`bridge_config_t` gets 16 bytes at its end.

## 8. Conclusion

The record chooses option B, with *7. Tailor*: ranges of the deployment, a module for each range or none, and two functions of the host.

- Option A stays for a project that maps ids of its own, such as a peer of another engine.
- Option C is rejected: a hidden state breaks Explicit. It comes back if one range must serve modules that the deployment cannot list.
- Option D is rejected: an index that the allocator can give out breaks Deterministic. It comes back if the allocator can hold back each index that the host names, at no cost to a spawn.

Each other behavior of *3. References* gets a verdict below. Each line also names its need, and what would bring an Out back:

- flecs keeps its low ids for its built-in parts: Out. A component of Bridge is no entity, so only the index 0 is kept, and each other range is stated. Needs: Explicit, Minimal. It comes back if a type must be an entity, with components of its own.
- EnTT `destroy(e, version)` sets the generation that the next id of the index gets: Out. `bridge_spawn_at` already places a stated generation, so a destroy that forces one adds API for the same result. Need: Minimal. It comes back if a host must set the generation of a free index with no spawn.
- EnTT `entt_traits` lets a project choose the bits of the index and of the version: Out. The id of Bridge is a fixed contract, which each module, backend and host reads alike. Needs: Modular, Portable. It comes back if a world needs more than 32 bits of index or of generation.
- A reserve of ids that the threads share, and a most count of entities, as Mass gives: In. Each module takes its ids from its block of `spawns`, and `[budget] entities` bounds the world. Need: Scalable.

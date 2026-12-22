# Clone

The question: how does a module make new entities that carry each component of others, with the same values, as one change?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. The owner asked for a copy of entities, and rejected the inheritance of flecs.
The owner approved four rulings: the policy of keep, the ban on writes in place, no copy of `BRIDGE_ON_DESTROY_KEEP`, and the check of grants.

## 0. Where it sits

A game makes many entities from one template: a bullet, an enemy, a tree, a pickup.
A template can be a group, such as a body with its wheels, whose fields name one another.
Today a module spawns each entity, and attaches each component with its value, one call each.
The module must know each component of the template, also those of other modules, and copy each value into the scratch arena.
A solution copies a list of entities as one change, at the barrier, and points the references inside the list at the copies.
It matters now: `clone` is a new entry of the module seam, and each backend must give it.

## 1. The problem

- A spawn and an attach for each component cost a call and the bytes of the value, for each component.
- A module cannot attach a component that it did not declare, so it cannot copy a component of a module that it does not know.
- A copy at the call reads columns that other systems of the phase can write: a race.
- Some components hold what one entity owns, such as an object of a GPU. A copy of the bytes gives one object to two entities.
- In a group, a field of a copy that names a member of the template must name the copy of that member. Else the wheels of the copy hang from the old body.
- An inheritance, as `IsA` of flecs, reads through the template at each read: Fast breaks.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *spawn*
  "spawn gives the id of a new entity at once. The entity has no component until a barrier applies an attach to it."
docs/extern/bridge_abi.h.md, *bridge_on_destroy*
  "A module keeps in a component of BRIDGE_ON_DESTROY_KEEP what it must release when the entity goes, for example an object of a GPU."
docs/extern/bridge_abi.h.md, *Grants*
  "read lets the module declare the component and read it. write also lets it write, attach and detach it."
docs/extern/bridge_abi.h.md, *References*
  "Bridge sees a new id only through an attach. So `add_system` and `observe` refuse a term that writes a type that holds references."
docs/extern/bridge.h.md, *bridge_run_phase*
  "A system sees the same state of the world for the whole of a phase. An entity that a phase makes is visible in the next phase."
```

## 3. References

Each link was read on 2026-12-10, the two of Unity again on 2026-12-11, and the one of Mass on 2026-12-21.

| Reference | The entry | What it does not copy | A group |
| --- | --- | --- | --- |
| flecs v4.2, `ecs_clone`: https://www.flecs.dev/flecs/group__creating__entities.html | `ecs_clone(world, dst, src, copy_value)` | The name | None |
| flecs v4.2, the prefabs: https://www.flecs.dev/flecs/PrefabsManual.html | `IsA` to a prefab | A component of `DontInherit` | The children of a prefab |
| Unity Entities 1.3, `Instantiate`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/api/Unity.Entities.EntityManager.Instantiate.html | `EntityManager.Instantiate` | `Prefab`, and each `ICleanupComponentData` | "Entity references on components that are being cloned to entities inside the set are remapped to the instantiated entities." |
| Unity Entities 1.3, `LinkedEntityGroup`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/api/Unity.Entities.LinkedEntityGroup.html | A buffer on the root | - | "EntityManager.Instantiate uses LinkedEntityGroup to instantiate the whole set of entities automatically." |
| Bevy, `EntityCloner`: https://docs.rs/bevy/latest/bevy/ecs/entity/struct.EntityCloner.html | `clone_entity`, `spawn_clone` | A component of `ComponentCloneBehavior::Ignore` | `linked_cloning` clones the entities of a linked relationship, and maps their ids. |
| EnTT v4.0.0, the registry: https://raw.githubusercontent.com/skypjack/entt/master/docs/md/entity.md | None: a loop over `registry.storage()` | What the loop leaves out | None |
| Unreal 5.8, the Mass Spawner of MassGameplay: https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-mass-gameplay-in-unreal-engine | A template of the registry: "a Mass Entity Template Registry instance that hosts information on available Entity templates". `FMassEntityTemplate` of MassEntityTemplate.h holds a composition and the initial values of its fragments. `GetOrCreateEntityTemplate` of `UMassEntityConfigAsset` builds it from the traits of a config. | - | None |

What the references teach:

- Each one copies the bytes of each component, and leaves out what one entity owns: a cleanup component of Unity, an ignored one of Bevy.
- Unity and Bevy clone a set at once, and remap each reference inside the set to the new entities.
- Unity takes the `Prefab` tag off the clone. Bridge has no default tag: a query states `BRIDGE_NOT`.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: `spawn`, and an `attach` for each component | No change. | A call and a copy of each value. Only the components that the module declared. | A module copies each value by hand, and remaps each field. |
| B. An entry `clone` of a list of ids. New ids at once, a copy of each component at the barrier, and a remap inside the list | One call for a group. No race: the barrier copies. | One more entry. | One call copies a group, and the copies keep their links inside it. |
| C. B, for one id only | A smaller statement. | A group takes one call per member, and the module remaps each field by hand. | A group costs a call per member, and the module remaps. |
| D. Inheritance, as `IsA` of flecs | One value for many entities. | A read through the template at each read: Fast breaks. | Many entities share one value, and each read goes through the template. |

## 5. Overlap

- `spawn` already gives an id at once from the block of the module, and the barrier already places a new entity.
- The barrier already moves the values of an entity that changes tables.
- The index of references already reads each new field of clear or cascade at the barrier. So a copy gets its entries with no new step.
- `describe` and the index already know the offset of each reference, so the remap needs no new data but the fields that keep.

Thus option B adds a change to the queue and a list of the fields that keep. A pass places the copies before the other entities move.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a call and a copy for each component | Yes: one call, and one copy at the barrier | Partly: a call for each member | No: a read through the template |
| Scalable | Yes | Yes | Yes | Yes |
| Future-proof | Partly | Yes | Partly | Partly |
| Modular | Partly: only the declared components | Yes | Yes | Yes |
| Composable | Partly | Yes: a template can hold components of many modules | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes: one entry | Yes | No |
| Explicit | Yes | Yes | No: the remap is the module's | Partly: a value that is not where it reads |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes: the state of the phase | Yes | Yes |
| Control | Yes | Yes | Yes | Yes |

## 7. Tailor

Option B is the base. The rows below give the forks, the choices, and the needs that settle them.

| Fork | Decision | Need |
| --- | --- | --- |
| The entry | `clone(at)` reads a `bridge_clone_t`: a count, a list of source ids and room for the new ids. It writes a new id for each source at once, as `spawn` does, and gives the count. | Minimal |
| Which state | The components that each source carried before the barrier, with the values that they hold when the phase ends. The changes that the barrier applies to a source do not reach its copy. | Deterministic |
| The remap | In each copied value, a reference of any kind that names a source of the same call names its copy instead. A reference out of the list stays as it is. | Explicit |
| A source twice | Each gets its own copy. A reference to it names the first copy. | Deterministic |
| After the clone | An attach or a detach of a new id, in the same phase, applies over the copy at the same barrier. | Explicit |
| A prefab | A tag of the module that states `BRIDGE_ON_CLONE_SKIP`. Each query states `BRIDGE_NOT` of it. No copy carries the tag, so the template alone keeps it, as Unity's `Prefab`. | Explicit, Minimal |
| `BRIDGE_ON_CLONE_SKIP` | `on_clone` of a declaration: `BRIDGE_ON_CLONE_COPY` or `BRIDGE_ON_CLONE_SKIP`. 0 is refused. A type of `BRIDGE_ON_CLONE_SKIP` is never copied, as each type of `BRIDGE_ON_DESTROY_KEEP`. All declarers agree on it, at a reload too. | Explicit |
| `BRIDGE_ON_DESTROY_KEEP` | Not copied: its declarer stated that one entity owns what it holds. An observer of the module gives the copy its own, as Unity does. | Explicit |
| A husk | It carries only components of `BRIDGE_ON_DESTROY_KEEP`, so its copy carries nothing. | Explicit |
| A dead source, or one made in the same phase | The copy carries nothing: the phase saw no component on it. The id stays good. | Deterministic |
| A table and a toggle | The value is copied. A row of a toggle keeps its bit: on or off. | Explicit |
| A sparse set and direct-indexed | The value is copied, and the copy has it. | Explicit |
| A singleton | On no entity, so not copied. It may state either value of `on_clone`. | Explicit |
| A field of clear or cascade | Copied, then remapped. The index gets its entry, with the copy as holder, at the same barrier. | Explicit |
| The grants | The module must be able to write each component that it copies: its own namespace, or a grant of `write`. Else `clone` refuses the call, and names the component. | Modular |
| The statement of a system | None, as for `spawn` and `destroy`. No other system can name a new id in the phase, so no attach of it conflicts. | Minimal |
| The reservations | One id of `spawns` for each source, and `BRIDGE_CHANGE_BYTES` of 16 bytes for each source in `changes`. | Control |
| No room at the barrier | As for an attach: the copy stays empty, and the module fails at that barrier: `docs/extern/bridge.h.md`, *Running out*. | Explicit |
| The observers | As a spawn and an attach of each copied component: `BRIDGE_ON_ENTER` and `BRIDGE_ON_ATTACH`. | Explicit |
| `track_changes` | The copy marks each column where it writes a value, as an attach does. | Explicit |

`clone` refuses the call as `spawn` does: `spawns` of `BRIDGE_NONE`, a block used up, and a world with no more entities.
It also refuses a count of 0, a source of id 0, room outside the scratch arena, and a component that the module cannot write.

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | A change of 24 bytes and 16 for each source. At the call, a read of each source for the grants. At the barrier, a pass that places the copies and copies their values, before any other entity moves. |
| BB-Native | The 13th entry, `clone`, in `enum native_entry` and `bridge_api_t`. `bridge_clone_t` and `BRIDGE_CHANGE_CLONE` come with the header. |
| BB-Wasm | The import `clone`, and the same types in the SDK. |
| The flag | `on_clone` takes 4 bytes in `bridge_declaration_t` and in `bridge_description_t`. Bridge keeps one bit for each type of the world, beside the bits of `BRIDGE_ON_DESTROY_KEEP`. Each SDK states `on_clone` in each declaration. |

### The versions

`BRIDGE_ABI` keeps 1 while the module seam is open: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.
`on_clone` grows `bridge_declaration_t` from 44 to 48 bytes, and `bridge_description_t` from 60 to 64. In a description, it comes last, so a kept description of 60 bytes still reads. Each module and host builds again.

## 8. Conclusion

The record chooses option B, with *7. Tailor*: the entry `clone` of a list, a copy of the state of the phase at the barrier, and a remap inside the list.

- Option A stays for an entity that is made of new values.
- Option C is rejected: a group would take a call per member, and the remap would be the module's. It comes back if no template holds more than one entity.
- Option D is rejected: a read through the template breaks Fast. It comes back if many entities must share one value that changes, and the copies cost more than the reads.

Each behavior of *3. References*, and its verdict:

- Unity `Prefab`: In, through `on_clone` of the declaration. A tag of `BRIDGE_ON_CLONE_SKIP` stays on the template, and no copy gets it.
- Bevy `ComponentCloneBehavior::Ignore`: In, through the same flag, for each type.
- flecs `DontInherit`: In, as `BRIDGE_ON_CLONE_SKIP`. Inheritance itself stays out with option D.
- Unity `LinkedEntityGroup`, a group kept on the root: Out. The module states the list at each call, so no buffer hides a member: Explicit. It comes back if a host must clone a group that no module lists.
- Bevy `linked_cloning`, a group that follows its reference fields: Out. A copy would reach entities that the call did not name: Explicit. The entry `holders` lists such a group. It comes back if `holders` cannot list a group, such as one of many levels.
- A copy into an entity that exists, as flecs `dst` and Bevy `clone_entity`: Out. It would mix two sets of components, and an attach of each value does it already: Minimal. It comes back if a module must refill many live entities from one template in each phase.
- flecs `copy_value` false, a copy of the types alone: Out. A value of zeros is no stated value, and an attach of `BRIDGE_ZEROED` gives it where a module wants it: Explicit. It comes back if the copy of the values costs more than the writes that follow it.
- The name, which `ecs_clone` leaves out: Out. Bridge has no names of entities, so there is none to copy. It comes back if Bridge ever names entities.
- The child slots of flecs: Out. A group clone gives the new ids in the order of the sources, so a module maps a slot by its place. Needs: Minimal, Deterministic. It comes back if a template group must give each copy a member that the order cannot give.
- A clone function of each type, as Bevy can state: Out. `clone` copies the bytes, and an observer of the module mends the copy. Bridge calls no code of a type. Needs: Minimal, Modular. It comes back if a type needs a copy that no observer can mend.
- The move of the components, as Bevy `move_components`: Out. A clone and then a detach in the source do it. Need: Minimal. It comes back when a move costs less than the copy and the detach, by a profile.
- A scene of Bevy with patches of fields: Out. The module attaches a whole value after the clone. Need: Minimal. It comes back if many copies need patches that cost more than the attaches.
- The templates of Mass, built from configs with traits: Out. The data of the game builds them in a module or a host, and the clone of a template entity covers the spawn. Needs: Modular, Minimal. It comes back if a template must live outside the world.
- A copy into another world: In. The save of Bridge-Host makes it, with `SAVE_NEW_IDS`, and remaps each reference. Need: Composable. Its case in tests/cases/save/save.toml of Bridge-Host loads a save with new ids.
- The prefab types of a language, as flecs gives in C++: Out, a matter of an SDK. Need: Modular. It never comes back in Bridge, since a type of a language is no contract.
- A cache of the layout of a tree of prefabs: Out. Need: Minimal. It comes back if the clone of trees costs much in a measure.

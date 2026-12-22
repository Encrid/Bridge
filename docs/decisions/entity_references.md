# Entity references

The question: how does Bridge know which fields hold the id of an entity, and what happens to them when that entity goes?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. The owner asked for a field kind of an id, and rejected the pairs of flecs.

## 0. Where it sits

A component can hold the id of another entity in a `uint64_t`: a parent, a target, an owner, a link of a chain.
Bridge does not know that the field is an id. Thus it cannot clear the field when the entity goes.
It cannot destroy what hangs from the entity, or find who holds the id.

A save, a load and a clone must also change each id to a new one. They need a list of their own to find the ids.
A solution states in the descriptor which fields are ids, and what the destroy of their entity does to them.
A hierarchy is then a module over such a field, and not a part of Bridge.
It matters now: it adds names to the type set, kinds to `enum bridge_field_kind`, a key to the budget and an entry to the module seam.

## 1. The problem

- A field of `uint64_t` can be an id, a count or a hash. Only its author knows.
- An id outlives its entity, and its generation tells that it is stale. Nothing tells the holder.
- To clear or destroy each holder of a gone entity, Bridge must find the holders. A walk of each component at each destroy breaks Scalable.
- A system writes a field in place, with no call. Bridge cannot see a new id that way.
- A pair of flecs makes a table for each target. Many targets make many tables: Scalable breaks.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *bridge_entity_t*
  "A new entity can take the index of a destroyed one, with another generation. Thus the old id names nothing."
docs/extern/bridge_abi.h.md, *bridge_entity_t*
  "To follow a reference costs two loads. For a relation that a system walks in each phase, use a query."
docs/extern/bridge_schema.h.md, *The type set*
  "A pointer, size_t and intptr_t are not in the set."
docs/extern/bridge_abi.h.md, *bridge_on_destroy*
  "enum bridge_on_destroy tells what the destroy of an entity does to the component."
docs/extern/bridge_abi.h.md, *describe*
  "A cursor, a path such as game:Body.at.z or a reader of a file is a helper over the description."
docs/intern/storage/storage_inside.h.md, *What storage is made for*
  "A term names one type: no pairs, no wildcards, no or-terms."
```

## 3. References

Each link was read on 2026-12-10.

| Reference | How a field is an id | When the target goes | Who finds the holders | A remap |
| --- | --- | --- | --- | --- |
| Unity Entities 1.3, `Instantiate`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/api/Unity.Entities.EntityManager.Instantiate.html | A field of the type `Entity` | Nothing: the version of the id tells that it is stale | Nobody | Inside a group that `Instantiate` copies, from the offsets of the fields |
| Unity Entities, `EntityRemapUtility.cs`: https://raw.githubusercontent.com/needle-mirror/com.unity.entities/master/Unity.Entities/EntityRemapUtility.cs | The same | - | - | An id of the group becomes the new one. An id outside it stays. |
| Bevy 0.20.1, `MapEntities`: https://docs.rs/bevy/latest/bevy/ecs/entity/trait.MapEntities.html | `#[entities]` on a field | - | - | For a scene and a clone |
| Bevy 0.20.1, `RelationshipTarget`: https://docs.rs/bevy/latest/bevy/ecs/relationship/trait.RelationshipTarget.html | `#[relationship]`: one field of the source | `linked_spawn` despawns each source. Else the relation goes. | A component on the target holds the sources, kept by hooks | - |
| flecs v4.2, the traits: https://www.flecs.dev/flecs/ComponentTraits.html | A pair, `ecs_pair(rel, target)`, in the type of the entity | `OnDeleteTarget`: `Remove`, `Delete` or `Panic` | A wildcard query | - |
| flecs v4.2, the relationships: https://www.flecs.dev/flecs/Relationships.html | The same | - | - | Many targets make many tables. `DontFragment` keeps a pair out of the tables. |
| EnTT v4.0.0, the registry: https://raw.githubusercontent.com/skypjack/entt/master/docs/md/entity.md | A field of `entt::entity` that the code knows | Nothing | Nobody | `continuous_loader` and `map` of each field, by hand |

What the references teach:

- A remap needs only the place of each id field. Unity reads the offsets, and Bevy asks the type.
- A policy on the destroy of the target needs the holders. Bevy keeps them in a component of the target, and flecs in its tables.
- Bevy and flecs give the policy per relation, not per component: a component can hold two relations of two policies.
- A relation in the archetype, as a pair of flecs, splits the tables by target. flecs added `DontFragment` against it.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: a `uint64_t` that the module knows | No change. | No policy, no remap, no holders. Each project writes it again. | Each project writes its own policy and remap, and no two agree. |
| B. A type of the type set for an id, with the policy in its name. An index of the holders for the fields that have a policy, sized by the budget | The descriptor states each id and its policy. A destroy finds its holders in the index. | An index that costs memory for each reference. A field with a policy changes only by an attach. | Each field states its policy, and a destroy finds each holder. |
| C. As B, with one policy for each type, in `bridge_declaration_t` | One field in a struct. | A component with two relations of two policies needs two components. The policy is far from the field. | Two policies on one component need two components. |
| D. As B, and Bridge reads each written column again at the barrier, to keep the index right after a write in place | A system can write the id in place. | A read and a find in the index for each row of each written column, at each barrier, also when no id changed. | A system writes ids in place, and each barrier reads each written row. |
| E. Pairs and wildcards, as flecs | A query can match by target. | A table for each target, and a larger query engine: Scalable and Minimal break. | Queries match by target, and the tables split for each target. |

## 5. Overlap

- `describe` already gives the kind and the offset of each field. A save or a clone that knows the kind of an id needs nothing more to remap it.
- `enum bridge_on_destroy` states what a destroy does to a component. It says nothing of a field that names the gone entity.
- The fold of a barrier already lists each entity that it destroys. The policy needs that list, and the holders of each one.

Thus option B adds the names, the kinds and the index. The rest is in Bridge.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | Yes | Yes: work only for a destroy and an attach of a reference | Yes | No: a read of each written row at each barrier | No |
| Scalable | Yes | Yes: the cost grows with the holders of what goes | Yes | Partly | No: tables for each target |
| Future-proof | No | Yes | Partly | Yes | Partly |
| Modular | Yes | Yes: a hierarchy is a module | Yes | Yes | No: a hierarchy in the core |
| Composable | No: each project has its own form | Yes | Yes | Yes | Yes |
| Extensible | Partly | Yes: the holders serve any relation | Partly | Yes | Yes |
| Minimal | Yes | Yes: names of the type set, and one entry | Partly: a field of a declaration | No | No |
| Explicit | No: an id looks like a number | Yes: the name of a field states its policy | Partly | Yes | Yes |
| Portable | Yes | Yes | Yes | Yes | Yes |
| Deterministic | Yes | Yes | Yes | Yes | Yes |
| Control | Yes | Yes: the index is a key of the budget | Yes | Yes | No |

## 7. Tailor

Option B is the base. Each fork has a row: what Bridge does, and which need chose it.

| Fork | Decision | Need |
| --- | --- | --- |
| The names | Three types of the type set, each a `uint64_t`: `bridge_ref_keep_t`, `bridge_ref_clear_t` and `bridge_ref_cascade_t`. The name states the policy, so no field has a policy by its absence. | Explicit |
| Keep | The field keeps the id when its entity goes, and the generation tells that it is stale. It costs nothing, and is in no index. | Fast, Control |
| Clear | When the entity goes, the barrier writes 0 into the field. | Explicit |
| Cascade | When the entity goes, the barrier destroys the holder too, in the same barrier, and the holders of the holder after it. | Explicit, Deterministic |
| The index | A field of `bridge_ref_clear_t` or `bridge_ref_cascade_t` that is not 0 is an entry of the index. | Scalable |
| The budget | `[budget] references` states how many fields of clear or cascade the entities can carry at one time, 0 or not, or `BRIDGE_NONE`. A barrier counts them from the sets, before it moves a row. | Control, Deterministic |
| No index | With `BRIDGE_NONE`, `declare` refuses a type with a field of clear or cascade. A field of keep needs no index. | Explicit |
| A write in place | `add_system` and `observe` refuse a term of `BRIDGE_WRITE` on a type with a field of clear or cascade. Its cell of `write` is 0. Only an attach changes it. | Fast |
| An attach | The barrier reads the fields of clear and cascade in the value, and changes the entries of the holder. | Explicit |
| A dead id | A field of clear that names a dead entity gets 0 at that barrier. A holder whose field of cascade names one is destroyed before the barrier returns. | Explicit, Deterministic |
| The holders | A new entry `holders`: the ids of the entities whose component of a slot names an entity in a field of clear or cascade. | Extensible |
| A cascade and a grant | A cascade needs no grant: the declarer of the holder stated it, as with `BRIDGE_DELETE` at an unload. A holder with a component of `BRIDGE_ON_DESTROY_KEEP` becomes a husk. | Modular |
| A clear and the observers | A clear is a write in place: no observer hears it. With `track_changes`, it marks the column. | Explicit |
| A singleton | It can hold keep and clear. `declare` refuses a singleton with a field of cascade, since a singleton is never destroyed. | Explicit |
| Depth | A field of a struct and an item of an array count, at each depth. | Explicit |
| The settings | No setting fills a field of a reference: an id is no value of a config. | Explicit |
| The remap | `clone` remaps each reference inside its list of sources: `docs/decisions/clone.md`. For a save or a load, `describe` gives the kind and the offset of each field, and the host remaps from them. | Minimal |
| A hierarchy | A module: a component with a field of `bridge_ref_cascade_t` to the parent, and `holders` for the children. | Modular |
| A self-reference of cascade | A field of cascade can name its own holder. The destroy of the holder dooms it one time, so the walk ends. | Explicit |
| A self-reference of clear | A field of clear can name its own holder. When the holder goes, the barrier clears nothing, since the holder is gone. | Explicit |
| A self-reference of keep | A field of keep that names its own holder stays as it is, as each field of keep. | Explicit |

### describe

`enum bridge_field_kind` gets `BRIDGE_FIELD_REF_KEEP`, 17, `BRIDGE_FIELD_REF_CLEAR`, 18, and `BRIDGE_FIELD_REF_CASCADE`, 19.
`bridge_field_t` does not change.

### holders

`docs/extern/bridge_abi.h.md`, *holders*, gives the struct of the entry and its rules.
With `[budget] references` at `BRIDGE_NONE`, `holders` refuses the call.

### Running out

A change after which the entities carry more fields of clear or cascade than `[budget] references` is as an attach with no room in `columns`.
The entity stays as it was, and each module with a change of it fails at that barrier: `docs/extern/bridge.h.md`, *Running out*.

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | The index: an entry of 32 bytes for each field of `[budget] references`, and two heads of 4 bytes for each entity. A read of the reference fields of each changed entity. A walk of the holders of each destroyed one. Nothing for a world with `BRIDGE_NONE`. |
| BB-Native | The 12th entry, `holders`, in `enum native_entry` and `bridge_api_t`. The three types, `BRIDGE_HOLDERS` and the kinds in `bridge_module.h`. |
| BB-Wasm | The import `holders`, and its helper of a copy, as for `describe`. The three types and the kinds in the SDK. |

### The versions

The numbers `BRIDGE_ABI` and `BRIDGE_HOST_ABI` keep 1 while their seams are open: `docs/extern/bridge.h.md`, *BRIDGE_HOST_ABI*.
`bridge_budget_t` gets `references`, so its size changes from 64 to 72 bytes.

## 8. Conclusion

The choice is option B with the forks of *7. Tailor*: three names of the type set, an index for clear and cascade, and the entry `holders`.

- Option A stays for a field that is no id, or that its author keeps as a `uint64_t`.
- Option C is rejected: a component can hold two relations of two policies. It comes back if no component holds more than one relation.
- Option D returns as a setting when a profile shows an attach of a reference that costs more than a read of the rows.
- Option E is rejected: pairs and wildcards break Scalable and Minimal. It returns when a query must find its target in the archetype, and the list of a target term is too slow.

The behaviors of *3. References* that the tailor does not state:

- flecs `Panic`: Out. A destroy that one module queues would stop the module of a holder, which breaks Modular. It comes back if a project needs a destroy refused while a holder names its target.
- A removal of the component when its target goes, as flecs `Remove` and a Bevy relation: Out. The component can hold more fields than the reference, and a removal would drop them. A clear writes 0, which a reader tests: Explicit. It comes back if a component that holds only its reference must leave its holder, so that a query skips it.
- A remap, as Unity and Bevy give it: In. `clone` remaps inside its list, and a host remaps a save from `describe`.
- A query of the holders, as Bevy keeps them on the target: Out. The entry `holders` gives them for one target, and no term matches on them. A term would need the holders in the archetype, as option E, which breaks Scalable and Minimal. It comes back if a system must walk the holders of many targets in each phase.
- A term on the value of a reference field: Out. Such a term tests each row in each round. A target term follows the reference, and the module tests a value in its walk. Needs: Scalable, Minimal. It comes back if a profile shows that the test in the walk costs more than a term.
- A relation of Bevy that is one to one: Out. The entry `holders` gives the holders of a target, and a module refuses a second one, with no kind of its own. Needs: Minimal, Extensible. It comes back if many games need a second holder refused at the barrier.
- A field that names its own holder: In, with the rows of a self-reference in *7. Tailor*. Need: Explicit. The case `bridge_ref_cascade_t-a-holder-that-names-itself-goes-alone` of `tests/shared/cases/seam.toml` shows it.
- A relation of Mass with `bExclusive`, one relation for each role: Out. As for a relation that is one to one, a module refuses a second one. Needs: Minimal, Extensible. It comes back with the one to one relation.
- An element that Mass adds to each participant of a relation: Out. A reference adds nothing to its target, so a reference moves no table. Need: Fast. It comes back when a query must find the targets that have holders.
- The destruction policy of each role of a relation of Mass: Out. Bridge states keep, clear or cascade for each field, where the reference is. Need: Explicit. It comes back if a policy must depend on the target and not on the field.
- The policy `Splice` of Mass, which mends the relations of the holders after a destroy: Out. A field of clear goes to 0, and an observer of the destroy mends it. Needs: Minimal, Extensible. It comes back if many games need it, and an observer cannot do it.
- The policy `Custom` of Mass, an observer of the user: Out. A field of keep and an observer of the destroy give it, with no kind of its own. Needs: Minimal, Extensible. It comes back if a policy must run code of a module inside the barrier.
- A copy of entities into another world, with a remap: In, through the save of Bridge-Host with `SAVE_NEW_IDS`. A move is a copy and a destroy in the source world, so it has no entry of its own: Minimal. Need: Composable. The case of Bridge-Host is in its file tests/cases/save/save.toml: a reference to a saved entity follows its new id.

The verdicts on the hierarchies of the references:

- The list of the children in a stable order, as flecs gives: In. `holders` lists them in a stable order, which repeats on each run. Need: Deterministic.
- A depth that flecs keeps for each child: Out. A module of a hierarchy keeps it in a component. Need: Minimal. It comes back if many modules keep the same depth.
- The helpers that spawn a hierarchy, as Bevy gives: Out, a helper of an SDK. Need: Modular. It comes back never for Bridge: an SDK can give them.

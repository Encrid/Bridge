# Messages

The question: how does a system send a typed message to other systems, and to the host, with no entity for each message?
State: decided on 2026-12-11, by `docs/contributing/needs.md`: *8. Conclusion*. It is item D2 of the coverage list.

## 0. Where it sits

A game sends many short facts: a hit, a sound to play, a door that opened.
Today the only way is an entity for each fact, with a component that holds it, and an observer that hears it.
Each such entity costs a structural change and an id, and a module must destroy it again.
Bridge-Unreal built pools of event rows to avoid those spawns, which shows that a game needs a message of its own.

A solution gives a message type, a way to send a value of it, and a reader that sees each message once.
It matters now: lists, saves and the net blocks all build on what a barrier applies, and messages are one of those things.

## 1. The problem

- A message has no form but an entity. Each one costs a spawn, a table move and a destroy.
- Nothing ties a message to the barrier that made it, so a reader cannot tell old from new without its own marks.
- The host can write components, but it has no way to send one fact to the modules, or to read the facts they sent.
- A pool of event rows, as Bridge-Unreal made, keeps rows alive that hold nothing, and its order depends on the pool.

## 2. What is written

The place of each quote comes first.

```text
docs/extern/bridge_abi.h.md, *observe*
  "Bridge calls an observer one time at a barrier, and only if its list is not empty."
  "What an observer queues applies at the next barrier. Thus a chain of three observers takes three barriers."
docs/extern/bridge.h.md, *bridge_write*
  "So the next phase sees the edits as if a system of the module had made them."
```

## 3. References

Each link was read on 2026-12-11.

| Reference | The message | Who reads it, and when | How long it lives |
| --- | --- | --- | --- |
| Bevy, `Messages`: https://docs.rs/bevy/latest/bevy/ecs/message/struct.Messages.html | A value in a double buffer for each type | Each reader system pulls with its own cursor: "messages are only processed once per reader". | "If messages are not handled by the end of the frame after they are updated, they will be dropped silently." |
| flecs v4.2, observers: https://www.flecs.dev/flecs/ObserversManual.html | An event with data | "enqueue adds the event to the command queue when passed a stage." At a sync point, "most observers will also be invoked". | Until its observers ran: "the event data is copied in". |
| EnTT, the dispatcher: https://github.com/skypjack/entt/wiki/Events,-signals-and-everything-in-between | A value of any type | "Events are stored aside until the `update` member function is invoked". It "emits all the events queued so far at once". | Until `update` |
| Unreal 5.8, Mass signals: https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-mass-gameplay-in-unreal-engine | A named signal: "similar to an event without a payload sent to an entity." | The processors that subscribe to the name | Until processed |
| Unity Entities 1.3, structural changes: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/concepts-structural-changes.html | No message. An entity is the only form. | - | "Structural changes to the data in ECS are the primary cause of sync points." |

What the references teach:

- flecs, EnTT and Mass hold a message aside, and hand it to its listeners at one point. Each listener sees it once.
- Bevy lets each reader pull at its own pace, and drops what a reader did not read in time, with no word.
- No reference makes an entity for a message, and Unity's docs name the cost of a structural change.

## 4. The options

| Option | Pros | Cons | What it gives in the end |
| --- | --- | --- | --- |
| A. The current state: an entity for each message | No change. | A structural change and an id for each message. No host access. | Messages that cost an entity each, and that the host cannot read or send. |
| B. Pull, as Bevy: each reader system reads with its own cursor | A system reads in its own phase, in parallel. | The host runs phases in any order, so no frame bounds a message. A reader that never runs either loses messages with no word, or holds them all. | Readers in parallel, with a lifetime that the order of the host decides. |
| C. Push, as flecs, EnTT and Mass: the barrier hands the messages of its queues to observers of the type | Each observer sees each message once, in run order, whatever the phases. A barrier bounds each message. | A reader is an observer, so it runs at the barrier and not in a phase. | Each message heard once by each observer, at one barrier, with no entity. |
| D. A table of the messages of the last barrier, which the systems of the next phase read | Systems read with spans, as for a table. | A system in the phase of the sender, or in a later phase, misses the message with no word. | Reads with spans, and messages that some systems never see. |

## 5. Overlap

- A send is a change: it goes into the queue of the module, counts in `changes`, and applies at the barrier in run order. The fold already orders those.
- An observer already runs at the barrier, once, with a list in the span region. A message observer gets the messages as its list.
- `bridge_write` already queues host edits as a module, at a barrier. A host send is one more kind of edit.
- A message type is a declared type, so `describe`, grants, slots and access already serve it. Only its storage differs.

Thus option C adds a storage kind, the 15th entry, an event, an edit kind, a budget and a host read.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a structural change for each message | Yes | Yes: one copy into the queue, one into the list of each observer | Yes |
| Scalable | No: each message is an entity of the index | Partly: what a reader holds grows with what it missed | Yes: a barrier holds only its own messages | Yes |
| Future-proof | No | Partly | Yes | Partly |
| Modular | Partly: the pool of one module serves no other | Yes | Yes | Yes |
| Composable | Partly | Partly: a reader that does not run holds the messages of each other module | Yes | Partly |
| Extensible | Partly | Yes | Yes | Partly |
| Minimal | No: a spawn, a component and a destroy for each fact | Partly: a cursor for each reader | Yes: a send and an observer | Yes |
| Explicit | Partly | No: a late reader loses messages with no word | Yes: each message reaches each observer once, and a message that does not fit fails its sender | No: a late reader loses messages with no word |
| Portable | Yes | Yes | Yes | Yes |
| Deterministic | Partly: the order of a pool | Yes | Yes: run order | Yes |
| Control | Partly | Partly | Yes: `[budget] messages` | Yes |

## 7. Tailor

Option C is the base. A row below states a fork, what was chosen, and which need chose it.

| Fork | Decision | Need |
| --- | --- | --- |
| The type | `declare` with the storage `BRIDGE_MESSAGE`. Its kind is a struct or a tag. No entity carries it, so `attach`, `detach`, `clone` and `resize` refuse it. | Explicit |
| Its fields | Lists, strings, and references that clear or cascade are refused. A message has no row, so no block and no index entry can follow it. A reference that keeps is a plain id. | Minimal |
| The send | The entry `send(slot, ptr)`: the value in the scratch arena, or `BRIDGE_ZEROED`. It needs the type to be writable for the module, as an attach does. | Explicit |
| The queue | A send is a change: `BRIDGE_CHANGE_BYTES` of the size of the type, in `changes`. The barrier takes it in run order, as each change. | Deterministic |
| The reader | An observer whose events are `BRIDGE_ON_MESSAGE`, with one term: the message type, read. It hears no other event. | Explicit |
| The list | The list of a message observer holds the values of the messages, in run order, `size` bytes each. Bridge calls it once at the barrier, if the list is not empty. | Fast |
| A chain | What a message observer sends goes into its queue, and reaches the observers at the next barrier, as each change of an observer. | Deterministic |
| The lifetime | An observer hears a message at the barrier that applied it. The batch keeps what one call of the host applied, until the next call. | Minimal |
| The room | `[budget] messages` bytes of the host memory hold the batch. No module reads it, so it needs no place in the shared memory. `BRIDGE_NONE` refuses each message type at `declare`. | Control |
| No room | A message that does not fit is dropped, and its sender fails at that barrier. The record names `[budget] messages`. | Explicit |
| The host send | `BRIDGE_EDIT_SEND` of `bridge_write`, with `id` 0. It applies at the barrier of `bridge_write`, as each edit. | Minimal |
| The host read | `bridge_read_messages` copies the values of one type from the batch, in run order, and gives their count. | Explicit |
| The usage | `bridge_usage` gives the use of the batch, and its high-water. | Control |
| A reload | A reload is a call of the host, so its first barrier empties the batch. No relay runs for a message. | Minimal |
| An unload | The messages of a type that goes are dropped with it, so no new type reads them. | Modular |

### The costs

| Part | What it adds |
| --- | --- |
| Bridge | A send copies its value into the queue. The barrier copies each message into the batch, then into the list of each observer of its type. A barrier with no message does nothing more. |
| BB-Native | The 15th entry, `send`. `BRIDGE_MESSAGE` and `BRIDGE_ON_MESSAGE` come with the headers. |
| BB-Wasm | The import `send`, and the same items in the SDK. |
| Bridge-Host | `[budget] messages`, `BRIDGE_EDIT_SEND` and `bridge_read_messages`. |
| Bridge-Unreal | The pooled event rows can become messages. |

### Snapshots

The batch lives only until the next call of the host, so a snapshot between steps holds the messages of one call at most.
Item N2 states whether its snapshot carries them, or takes the snapshot before the barrier that makes them.

## 8. Conclusion

The record chooses option C, with *7. Tailor*: a message type, a send that queues it, and observers that hear it at the barrier.

- Option A is rejected: a message costs an entity and a structural change. An entity stays the form of a message that must last past one barrier. Option A comes back if no game sends more than a few messages a frame.
- Option B is rejected: with no frame, a reader that does not run loses messages with no word, or holds them all. It comes back if a reader must read in its own phase, in parallel.
- Option D is rejected: a system in the phase of the sender misses the message with no word. It comes back if the host gains a fixed order of phases, so each reader runs after each sender.

The behaviors of the references that the tailor answers, each with its verdict, its reason, its need, and the condition that brings an Out back:

- A Mass signal is "sent to an entity": Out. A message of Bridge has no target: a field that keeps names the entity, and the observer reads it. Need: Minimal. A target comes back if an observer must hear only the messages to entities that its query matches.
- Bevy `MessageMutator` lets a reader change a message for the next readers: Out. An observer reads its message with `BRIDGE_READ`, from a copy of its own. Need: Deterministic. It comes back if a chain of observers cannot send a new message in place of a change.
- EnTT named queues keep more than one queue of one type: Out. The type is the name of the queue, so a second queue is a second message type. Need: Minimal. It comes back if one type must reach two sets of observers at different points.
- EnTT `update` delivers the queued events when the user calls it: Out. The barrier of each call of the host delivers the messages, and no other call does. Need: Deterministic. It comes back if a host must keep the messages of a type past a barrier.
- A Mass signal sent with a delay arrives after a time: Out. No result of Bridge depends on the time. A sender that must wait keeps the value in a component, and sends it later. Need: Deterministic. It comes back if a delay in barriers serves a game that a component cannot serve.
- flecs `ecs_emit` and EnTT `trigger` call the listeners at once, inside the call of the sender: Out. A send queues, and the observers hear it at the barrier, in run order with the other changes. Need: Deterministic. It comes back if an observer must run before its sender goes on.

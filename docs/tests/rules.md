# The rules of Bridge

This document gives the rules that `tests/rules` checks, and the cases of `tests/shared/cases/rules.toml` that run them.
`docs/contributing/tests.md`, *The method*, tells how a rule test works.

## A run of a rule

A rule is 1 case, and it has 1 part or more. Each part has a generator of its own.
A part runs its fixed seeds first: 1 to its count in `tests/rules/rules_parts.c`. Then it runs each seed that the case or `test --seeds` gives.
The last line of a run tells that the rule holds. A failed seed goes into the list `seeds` of its case, and stays there.

A part tells how often it reached each branch that its claim needs. A part whose fixed seeds never reach one of them fails.
So a run reaches each branch every time, and not by chance.

The line `inputs: ` has 1 digest for each seed of the case. Each part whose seeds all give the same inputs also fails.
The digest holds no seed, no path and no time.

Each fault of the list `false` runs 1 part, with a cut of the test build or with a false word. It must break the part.
`rules <part> --seeds <count> --from <seed>` runs 1 part by hand. `--first` stops at the first failed seed.

## The rules

| Rule | The claim | The parts |
| --- | --- | --- |
| `refused` | A refused call of the host or of a module changes nothing. So does each wrong word of an image that is refused. | `refused`, `entered`, `turned` |
| `memory` | A call of the system that fails at any place is told, and the world stays as it was. | `swept`, `memory` |
| `stated` | A config of the host is taken, or its first fault is told and there is no world. | `deployed`, `backed`, `ranges`, `budget`, `posed`, `unfit` |
| `descriptor` | The descriptor of a type gives the layout that C gives, or it is refused. | `declare`, `worded` |
| `statements` | A wrong word of a call of a module is refused, and its twin with no fault is taken. | `abi-fault`, `word`, `named`, `stated`, `terms`, `found` |
| `retype` | A type that changes keeps each value that fits its new layout. | `reload`, `relay`, `relisted`, `moved`, `swaps` |
| `world` | After each barrier, the world, its lists and its records are those of a model of the calls. Only a write in place with no write term is told, with its system. | `world`, `called`, `stray`, `strayed`, `doom`, `clone`, `match`, `alloc`, `room`, `full`, `cells`, `changes`, `filtered`, `aging`, `late`, `grown`. Of an unload and of the room: `leaves`, `written`, `heir`, `posts`, `leads`, `given`, `gaps`, `placed`, `emptied`, `tight`, `outgrown`, `orphans`, `strips`, `staked`, `counted`, `unload-held`, `unload-policy` |
| `modules` | A module that loads, reloads, fails or goes leaves the modules, the ids and the memory of the model. | `load`, `lives`, `refail`, `reclone`, `churn`, `share`, `ranged`, `workers`, `usage`, `listed` |
| `phase` | A phase runs each system 1 time, in the order of the pairs, of the accesses and of the registration. The answers give the records and the counts of the model. | `levels`, `answers`, `turns`, `slices`, `gone`, `chain`, `log`, `ring`, `mapped`, `barred` |
| `settings` | A setting gives the bytes of the model, or 1 refusal. | `settings`, `filled` |
| `peers` | A world that takes the images and the deltas of another is equal to it. | `delta`, `size`, `determinism`, `joined`, `failing`, `retyped`, `guest`, `remains`, `halted`, `brim`, `returned`, `shares`, `dropped`, `traces`, `sought` |
| `spoiled` | An image or a delta with a wrong part, or of a world of another shape, is refused. Any other gives a valid world. | `spoiled`, `forged`, `crowded`, `older`, `systems`, `shape` |
| `cuts` | Each cut of `src/bridge/bridge_cuts.def` breaks the run of its rule. | `cuts` |
| `guarded` | The test build with no cut holds the first 24 parts. It reads or writes no byte past a block of its heap, and no phase takes memory. | `guarded` |
| `fenced` | The same claim, for the other parts. | `fenced` |

The programs `region` and `pool` hold the rules of the free space and of the pool: `tests/shared/cases/region.toml` and `tests/shared/cases/pool.toml`.
`tests/shared/drawn.py` runs the rules of the parts in Python. They hold the tools of `tools`, the artifacts of the package, the trees and the caches of the toolchain, and the texts of the tree.

## The texts

Each rule also holds this claim: a record of Bridge is a text that `docs/extern` states, from its start to its end.
The rules read the texts from the documents, and never from the source. Thus a changed text fails until the document tells it.

A quote with a space in it is a text. A changing part can hold any text, but a `<reason>` is a text of the documents too.
The documents state 1 text for `attach`, `detach`, `resize` and `send`, and for a system and an observer. The rules know these words.
The claim leaves out what a module writes in its log.
A record also comes only on a thread that calls the world, and never on one of the pool.

A run prints the first record of each text after `says: `. So the check of the messages sees which of them a rule reached: `.toolchain/docs/said.py.md`.

## The work

The part `relay` also gives old descriptions that no Bridge wrote: many types, many old names, and types that hold one another too deep.
It compares the steps of the relay with the bytes of the set, and it measures no time. `docs/intern/bridge/bridge_work.c.md` tells what a step is.
Only the test build counts steps, so the program `rules` always reads 0. The rule `guarded` runs `relay` in the test build with no cut, and holds this claim there.

The part `aging` needs a world that is older than 2^31 ticks. The test build moves the tick by 2^26 at each step: `docs/intern/bridge/bridge_ticks.c.md`.
In the program `rules`, the tick passes one multiple of 2^29. The rule `fenced` runs `aging` in the test build with all its seeds, and holds this claim there.

The test build takes its memory from `tests/support/guard.c`. Each block ends at a page with no access, and a freed block loses its pages.
So a read past a block ends the run. A byte that nobody wrote holds a pattern, and not a 0.

While a phase runs, that build counts each call of Bridge that takes a block, pages or a thread. A seed with such a call fails.
So `guarded` and `fenced` hold this claim for each part: a phase and its barriers take no memory. The program `rules` cannot count these calls.

Each part also holds the claims of the world. `tests/rules/rules_inputs_laws.c` and `tests/rules/rules_inputs_back.c` judge them in 1 place:

- After each phase, what `bridge_usage` tells of the world is what its lists hold. That is the modules, systems, types, terms and bytes of the shares.
- After a phase, a write or an unload, no table of a world that tracks changes has a change at the tick of now.
- After 1 phase of 2, the world goes back to the image from before it. 1 time of 4 it waits for the next phase, so it goes back over 2. 1 time of 4 it goes back only before the next phase, after the calls of the host. Then it goes on, by a delta if it tracks changes, else by the newest image. Each time it gives the bytes that are due.
- Such a delta holds no section that is longer than the whole one. After 1 barrier, it holds no block of the heap with the bytes that it had. It holds no reference that stays, if each holder of its target keeps its references.
- At its end, a world takes its own image and gives the same bytes. Then it unloads its modules, and it uses nothing of its budget but entities.

The first 2 claims hold in each seed, and the others in 1 seed of 4. The other seeds run a world as a host does.
The part goes on after that as if nothing had happened, so its own claims hold for a world that an image made.
An apply drops the marks of the rows. So a part that judges the length or the bytes of a delta calls `inputs_stay`, and its worlds do not go back.
A part needs no such claim of its own.

Each part tells how many phases it ran. A part that runs none states `idle` in `tests/rules/rules_parts.c`, and any other part must run 1 or more.

## The model

A model is code of the test that tells the end of a call without the code of Bridge. It reads no header of `src`.
A part compares the world with its model after each step, and names the first difference with its seed.

# The rules of Bridge

This document gives the rules that `tests/rules` checks, and the cases of `tests/shared/cases/rules.toml` that run them.
`docs/contributing/tests.md`, *The method*, tells how a rule test works.

## A run of a rule

A rule is 1 case, or 2 if one would be too long, and it has 1 part or more. Each part has a generator of its own.
A part runs its fixed seeds first: 1 to its count in `tests/rules/rules_parts.c`. Then it runs each seed that the case or `test --seeds` gives.
The last line of a run tells that the rule holds. A failed seed goes into the list `seeds` of its case, and stays there.

A case runs on 1 processor, so a long one gets no help from more of them. A case takes at most half of `[test] timeout` on the slowest target.
A case that takes more is divided: its parts go to 2 rules, or its seeds to 2 cases. With `--more`, a run has only the seeds of its file, and another case has the fixed ones.
Such a run need not reach each branch, but each of its seeds must tell each count.

A part tells how often it reached each branch that its claim needs. A part whose fixed seeds never reach one of them fails.
So a run reaches each branch every time, and not by chance.

Each seed of the part must tell each count, or the part fails. A count inside the branch that it asks for is silent when no seed reaches that branch.
So `tests/shared/checks.py` fails for a count in a branch, and for one after a return that is no failure. It also fails for one that adds 1 to itself.

The line `inputs: ` has 1 digest for each seed of the case, or for each fixed seed if the case gives none. Each part whose seeds all give the same inputs also fails.
The digest holds no seed, no path and no time.

Each fault of the list `false` runs 1 part, with a cut of the test build or with a false word. It must break the part.
`rules <part> --seeds <count> --from <seed>` runs 1 part by hand. `--first` stops at the first failed seed.

## The rules

| Rule | The claim | The parts |
| --- | --- | --- |
| `refused` | A refused call of the host or of a module changes nothing. | `refused`, `entered` |
| `turned` | Each wrong word of an image or of a delta is refused, or a new world takes it too. | `turned` |
| `memory` | A call of the system that fails at any place is told, and the world stays as it was. | `swept`, `memory` |
| `stated` | A config of the host is taken, or its first fault is told and there is no world. | `deployed`, `backed`, `ranges`, `budget`, `posed`, `unfit` |
| `descriptor` | The descriptor of a type gives the layout that C gives, or it is refused. | `declare`, `worded` |
| `statements` | A wrong word of a call of a module is refused, and its twin with no fault is taken. | `abi-fault`, `word`, `stated`, `found` |
| `retype` | A type that changes keeps each value that fits its new layout. | `reload`, `relay`, `relisted`, `moved`, `versions`, `orders`, `olds` |
| `swaps` | A reload of a module or of a list is taken or refused as the model states. Each value that fits its new layout stays. | `swaps` |
| `world` | After each barrier, the world, its lists and its records are those of a model of the calls. Only a write in place with no write term is told, with its system. | `world`, `stray`, `strayed`, `clone`, `alloc`, `cells`, `late`, `gaps` |
| `filtered` | A system walks the rows that its terms select. What it and the host read as changed is what changed. | `filtered`, `leads`, `match`, `aging`, `written`, `changes`, `counted` |
| `room` | A change that finds no room, or that the module may not make, leaves its entity as it was. Each index, table and byte is free, held or in use as the docs state. | `room`, `full`, `grown`, `placed`, `emptied`, `tight`, `outgrown` |
| `unload` | An unload does with each type of its module what the policy states. The values, lists and references that stay are those of before. | `given`, `heir`, `leaves`, `posts`, `strips`, `unload-held`, `unload-policy` |
| `doom` | A barrier ends whatever the entities name. After it, no field of clear names a dead entity. A field of cascade names one only in a husk, or in an entity whose husk found no table. | `doom` |
| `modules` | A module that loads, reloads, fails or goes leaves the modules, the ids and the memory of the model. The lists give each term and each type as its module stated it. | `load`, `lives`, `reclone`, `churn`, `share`, `ranged`, `workers`, `usage`, `listed` |
| `phase` | A phase runs each system 1 time, in the order of the pairs, of the accesses and of the registration. The answers give the records and the counts of the model. The change of a later slice comes after that of an earlier one. | `levels`, `answers`, `turns`, `slices`, `gone`, `chain`, `log`, `ring`, `mapped`, `barred` |
| `settings` | A setting gives the bytes of the model, or 1 refusal. | `settings`, `filled` |
| `peers` | A world that takes the images and the deltas of another is equal to it. | `delta`, `size`, `determinism`, `joined`, `failing`, `retyped`, `guest`, `halted`, `brim`, `returned`, `dropped`, `sought` |
| `spoiled` | An image or a delta with a wrong part, or of a world of another shape, is refused. Any other gives a valid world. | `spoiled`, `forged`, `crowded`, `older`, `shape` |
| `cuts-first` to `cuts-sixth` | Each cut of `src/bridge/bridge_cuts.def` breaks the run of its rule. Row n of the table of the cuts is in 1 of the 6 rules, by n modulo 6, so no case is long. | The rule is its part. |
| `guarded` | The test build with no cut holds the parts of `refused`. It reads or writes no byte past a block of its heap, and no phase takes memory. | `guarded` |
| `fenced` | The same claim, for the parts of `turned` and `stated`. Those of `memory` need calls of the system that fail, so they do not run there. | `fenced` |
| `hedged` | The same claim, for the parts of `descriptor` and `statements`. | `hedged` |
| `railed` | The same claim, for the first 5 parts of `retype`: from `reload` to `relisted`. | `railed` |
| `fronted` | The same claim, for the last 2 parts of `retype`: `orders` and `olds`. | `fronted` |
| `banked` | The same claim, for the parts of `swaps` and `world`. | `banked` |
| `walled` | The same claim, for the parts from `filtered` to `doom`. | `walled` |
| `moated` | The same claim, for the parts of `modules`, `phase` and `settings`. | `moated` |
| `gated` | The same claim, for the parts of `peers` and `spoiled`. | `gated` |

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
Only the test build counts steps, so the program `rules` always reads 0. The rule `railed` runs `relay` in the test build with no cut, and holds this claim there.

The part `aging` needs a world that is older than 2^31 ticks. The test build moves the tick by 2^26 at each step: `docs/intern/bridge/bridge_ticks.c.md`.
In the program `rules`, the tick passes one multiple of 2^29. The rule `walled` runs `aging` in the test build with all its seeds, and holds this claim there.

The part `barred` needs a module whose count of publishes passes the end of its 32 bits. The test build moves that count by an odd step: `docs/intern/bridge/bridge_ticks.c.md`.
In the program `rules`, the count stays far below its end.

The program `rules` leaves out these claims, as only the test build can hold them:

| Part | Claim | What the test build does |
| --- | --- | --- |
| Each part | A phase and its barriers take no memory. After the last world, no block, reservation, event or thread is left. | It counts them. |
| `relay` | The steps of a relay grow as the bytes of the set. | It counts steps. |
| `aging` | A world older than 2^31 ticks. | It moves the tick by more than 1. |
| `barred` | A count of publishes that passes its end. | It moves the count by an odd step. |
| `changes` | An order of the most pairs is refused for its memory. | It refuses a block past a limit. |
| `changes` | Rooms, removed values and private memories near 2^32 bytes. | Such a block or reservation has memory only for a small part. |
| `workers` | The blocks of a world have the same bytes after each unload. | It counts the bytes. |

Each run of the test build with no cut first shows that it can do each of these: `tests/rules/rules_can.c`. If 1 stops working, the run fails.

The count of the steps of a `relay` is not among them: `tests/rules/rules_relay_large.c` fails itself if it counts none.
The step of the publishes is only read back there. So `barred` first sets a step of 0, and then only 1 slice sees a new table.
A hollow reservation is read back too. Without it, the claim of `changes` is the same and only takes more memory.

The test build takes its memory from `tests/support/guard.c`. Each block ends at a page with no access, and a freed block loses its pages.
So a read past a block ends the run. A byte that nobody wrote holds a pattern, and not a 0.
That build also counts the bytes of its blocks, the bytes of its reservations, and its events and threads. After the last seed of a part, no world is there, and each count must be 0.

The test build stops at each step of Bridge that C does not define, for example a shift past the width of a type.
The variable `undefined` of `.toolchain/config/variables.toml` gives the options.
A copy or a comparison with a null pointer is such a step, also for 0 bytes. Only the headers of Linux say that, so `tests/support/guard.h` says it for each target.

A part can let that heap refuse each block of more bytes than a number: `cut_limit` of `tests/support/cut/cut.h`. So the part `changes` asks for an order of 2^31 - 1 pairs, and the system gives no memory for it.

In that build, a block of 1 GiB or more takes only addresses. Its first 64 KiB have memory, and an access past them ends the run.
So `tests/rules/rules_kept_vast.c`, in the part `changes`, states rooms of changes near 2^32 bytes with no such memory.
A reservation of 1 GiB or more has memory only at its 2 ends, while a part asks for that by `cut_hollow`. So the same part loads a split module whose private memory ends near 4 GiB.

The part `workers` loads and unloads a split module 4 times. From the second time on, the blocks of the world have the same bytes after each unload.

While a phase runs, that build counts each call of Bridge that takes a block, pages or a thread. A seed with such a call fails.
So `guarded` and the 8 rules after it hold this claim for each part: a phase and its barriers take no memory. The program `rules` cannot count these calls.

Each part also holds the claims of the world. `tests/rules/rules_inputs_laws.c` and `tests/rules/rules_inputs_back.c` judge them in 1 place:

- After each phase, what `bridge_usage` tells of the world is what its lists hold. That is the modules, systems, types, terms and bytes of the shares.
- After a phase, a write or an unload, no table of a world that tracks changes has a change at the tick of now.
- After 1 phase of 2, the world goes back to the image from before it. 1 time of 4 it waits for the next phase, so it goes back over 2. 1 time of 4 it goes back only before the next phase, after the calls of the host. Then it goes on, by a delta if it tracks changes, else by the newest image. Each time it gives the bytes that are due.
- Such a delta holds no section that is longer than the whole one. After 1 barrier, it holds no block of the heap with the bytes that it had. It holds no reference that stays, if each holder of its target keeps its references.
- At its end, a world takes its own image and gives the same bytes. Then it unloads its modules, and it uses nothing of its budget but entities.
- A world also goes back to its first image before it ends. It runs its first phase 2 times from there. Both runs give the bytes and the answer of the first one. A reload starts this again: the first phase after the last reload runs again too. From the image before all reloads, both runs only give the same as each other, since the modules are others.
- Right after each such way back, the world gives the image that it took. If its systems have other terms than there, 1 fact follows them: whether the set that leads has a row. The part `leads` computes it.
- After each reload, a new world loads the last version of each module and takes the image of the world. It gives the same bytes and uses as much of each key of the budget. So nothing of an older version stays. `tests/rules/rules_inputs_peer.c` judges it.
- After a refused reload that stops no module, that holds too. After each reload that a new world meets, the world then takes its own image, in the seeds that move their worlds.
- With `track_changes`, a world takes an image before a reload. With the same types again, it gives a delta since that image, and a new world that takes both has the state of now. It refuses that image only if its modules state other terms or fewer spawns. A take between 2 reloads can hide a fault of the marks. So `inputs_be_calm` and seed 5 of each 8 make pairs of reloads with no take between them, and judge a single one at the end. `tests/rules/rules_inputs_since.c` judges it.
- After such a reload, another world goes from the version before to this one, by a way where no module declares some of the types. The module finds them and gives them to an entity, or a value to a singleton, and then it does not name them. The world takes its own image, and a new world takes it too. `tests/rules/rules_inputs_orphan.c` judges it, for each module of the letter `t`: `tests/rules/rules_plan.h`.
- In such a world, a singleton keeps each number of its value: before the reload, after it, and after its own image. After its type ended, one of the same name has no value. `tests/rules/rules_inputs_lone.c` judges it. The claim reads no value that a module can write itself: by a call of its init, its reload or an observer.

The first 2 claims and the last 5 hold in each seed, and the others in 1 seed of 4. So does the own image after a reload. The other seeds run a world as a host does.
The part goes on after that as if nothing had happened, so its own claims hold for a world that an image made.
A part needs no such claim of its own.

The last 3 bits of a seed say what its worlds are, so the seeds 1 to 8 give each kind:

| Seed, without its multiples of 8 | A budget of far more tables | 62 types before the others | Goes back |
| --- | --- | --- | --- |
| 0, 4, 5 | no | no | no |
| 1 | yes | no | no |
| 2 | no | yes | yes |
| 3 | no | yes | no |
| 6 | yes | no | yes |
| 7 | yes | yes | no |

The seeds that go back all end in the same 2 bits. So a part never takes a choice of 2 or 4 from the last bits of its seed: `rules_turn` or the generator gives it.

A part that calls `inputs_stay` has no world that goes back. One that calls `inputs_run_once` has no phase that runs again:

| Parts | Call | Reason |
| --- | --- | --- |
| `aging`, `joined`, `guest`, `size`, `spoiled`, `strayed` | `inputs_stay` | They judge the length or the bytes of a delta. An apply drops the marks of the rows, so the next delta is another one. |
| The last world of `placed` | `inputs_stay` | It judges the bytes of the ids of a module in a delta. An apply makes each of these ids a new one. |
| The second world of `refused` | `inputs_stay` | It is the twin of the first one, which does go back. So the twin shows that no step depends on that. |
| `entered` | `inputs_stay` | It calls from other threads, which may not take an image. |
| `memory` | `inputs_stay` | It refuses the memory of each call in turn, also that of a take. |
| `stray` | `inputs_run_once` | Its module counts its runs in its own memory, which no image holds. |
| `answers`, `gaps` | `inputs_run_once` | They judge each record of a failure. A world counts its failures and the records that it held back, also those of a run more. |

The part `returned` leaves out its claim on an idle world in each seed that goes back, for the same reason as `placed`.

A module of a plan counts its runs in its own memory too. `plan_turn_libraries` keeps that memory with the first image, and gives it back with it.
So a run more makes the calls of the first run. The modules `sliced-get`, `shown` and `queued` do so too.
It keeps the memory of a world too while a new world runs beside it. So the claims of the module go on after a reload.

A new world cannot take the image in 9 cases, and then the claim looks at no image. A refusal of the seed or of a module in any other case fails the part:

- A type has only a finder, or only a field that names it. No module of a new world declares it. The claim then looks for that finder or that field, and it fails if nothing holds the type.
- A module finds a type, or has a field of one, that a later module of the list declares. No new world can load it at that place. The text of the refusal must say so.
- A module stopped. It has no system in its world.
- The modules keep in their own memory what they tell, and a native module has 1 memory for all worlds. `entered` calls `inputs_meet` for that, and `inputs_run_once` does it too.
- `swept` refuses 1 call for memory in each reload. A new world would take that refusal in its place, so `swept` calls `inputs_meet` too.
- `ranged` reloads a module that takes more bytes than its own share, after an image brought a larger one. A new world gets that share after the load only, so `ranged` calls `inputs_meet` for these reloads.
- The last world of `share` reloads a module whose reload adds no system. A load of it adds 1, so `share` calls `inputs_meet` before that world.
- The second module of `reclone` declares a type in its load, and not in its reload. So a seed with that module calls `inputs_meet`.
- `cells` judges a type that has its first id again after 2 reloads. A take between them would see the type at the other id, so `cells` calls `inputs_meet` for these 2.

A reload writes no setting into the component of its module. So a new world loads the last version with no such component.

The claim keeps what the host gave to a world, up to a limit. It is 16 worlds at a time, and for each of them 64 loads and 64 items in a list. A module that the host gives as bytes has at most 65536 of them.
Past a limit nothing is kept of the world, and its next reload fails the part.

A part whose worlds reload states `RULES_RELOADS` in `tests/rules/rules_parts.c`, and `RULES_ORPHANS` if one of them goes a way with orphans. It states `RULES_OLDER` if one of its worlds runs again from an image of before its reloads: `tests/rules/rules_inputs_rerun.c`. It states `RULES_LONE` if a number of a singleton of such a way is compared after the reload: `tests/rules/rules_inputs_lone.c`. It fails if no new world took an image, if no such way was judged, or if no world ran again from there. It also fails if no such number was compared with no module, or none with a finder only.

A part that does more than its row states fails too. Only the seeds of the row decide that. More that comes from the seeds of a file, or from seeds past those of the row, is printed and fails nothing.

Each part prints what became of its new worlds. They take the image, have a stopped module, cannot load a module so early, or lack a type. The worlds with orphans and the refused reloads have a line of their own. A line tells how many deltas over reloads were judged.

Another line tells how many of these ways began, were judged, were refused as the page says, and had no rows. Then a line tells in how many of them a number of a singleton was compared, with no module or with a finder only. The next one gives the reason of each reload that began none.

Any other part that runs a phase must have a world that goes back, or it fails. It needs none only if each of its seeds that can go back calls `inputs_stay` before its first phase. Each part prints how often its worlds went back, went on by a delta, waited and ran again.
The rules `world`, `filtered`, `room`, `unload`, `modules`, `phase` and `peers` fail if the worlds of all their parts together never did 1 of these 4.

A world counts as one that ran again only if its answer was compared with that of its real run. Its bytes are compared too. A world that stopped in its first phase has no image after it. Then the second run must have none either.

Each part also prints how many worlds ran again from before their reloads, and how many refused that image.
It prints too how many had other modules or types at their end than in their first image.

Each part tells how many phases it ran. A part that runs none states `idle` in `tests/rules/rules_parts.c`, and any other part must run 1 or more.

## A reload that is compared

`olds` has a model of a part of a reload, and not of all of it. It runs a draw in 2 or 4 worlds and compares them: `tests/rules/rules_kept_olds.c` and `tests/rules/rules_olds_waits.c`.

- The changes of a `shutdown` do what the same changes in a phase do.
- A reload while changes wait does what a phase with no system and then the same reload do. A chain of observers that still waits after that refuses it.
- A reload that its config alone refuses changes nothing, also while changes wait, and also for the last module of a list.
- A `shutdown` that queues nothing never stops its module, also with few tables.
- Refused reloads leave the use of the persistent arena as it was: `tests/rules/rules_olds_share.c`.
- The world takes its own image after each reload, also when a `shutdown` named ids that nobody got.

A model gives these results: `tests/rules/rules_olds_share.c` and `tests/rules/rules_kept_olds.c`.

- Each entity that a `shutdown` let hold a reference lives with the names of the model, or goes.
- After a reload that is taken, a module and each of its workers hold the ids of their `spawns`.
- A config that accepts a loss which no row makes is refused.

## What a module sees

The module `planned` follows the lines of a plan: `tests/rules/rules_plan.h`. Each of its systems and observers also reads its memory first, and says `strange memory` at a fault.
A part with such a record fails. `tests/modules/planned_see.c` and `tests/modules/planned_table.c` hold these claims, for each part that uses a plan:

- Its row of access is what its terms say.
- Each entry of the index names the place of its entity, and the row there holds the id. The empty column reads as 0.
- Each column begins at its alignment. A toggle has as many rows on as its count says.
- The index of a sparse set gives each row of the set, and nothing for another entity.
- Each region of the spans begins where the one before it ends. The arena and the heap lie past the index, and apart.
- After a barrier, the scratch arena is empty and all the room of changes is left.
- After a barrier, the slot of an observer with no trigger is empty.
- In a `shutdown`, the query of each system, the columns and the index of the entities give the same ids: `tests/modules/planned_ways.c`. A query can give none only after the record that its slot found no room.
- The same holds after each change of an exclusive system that makes entities, also after a query found no room: `tests/modules/planned_grow.c`. There, each value is the one of its entity too.
- An id that a system saw before gives the same row as a walk of all tables, or none. A `shutdown` after a load or a reload that failed asks it too. `tests/modules/planned_kept.c` keeps such ids.
- `holders` gives no more entities than have a row. An instance that no barrier saw finds its share in the ranges that it owns.
- 2 instances of 1 file share its memory. The older one gets its own plan back for its `shutdown`, and a `shutdown` with no plan fails its part.
- The header tells the size and the storage of each type, and which types the module writes in place.
- The settings are there in the first call, and gone after the first barrier.

A file that many modules share keeps 1 plan for all of them. The line `l 6` then lets each system only say that it ran.

## The limits

A set of types, systems or jobs is a list of words of 64 bits. So a rule must reach the second word too:

- In 3 seeds of 8, `plan_open` loads a module of 62 types before the others. So the types of the other modules lie in 2 words. Seed 2 is one of them, and its worlds go back too.
- A part that counts modules or types lets this module go after its first load. The types that came after it keep their ids.
- `levels` gives a world 63, 64, 65, 127, 128 or 129 systems or observers, over as many modules or fewer. The first write triggers only those of the second word.

These worlds have no such module, and no part turns it off in full:

| World | Reason |
| --- | --- |
| Each world that takes a seed: `joined`, `turned`, and `swept` for the call `bridge_seed_image` | `docs/extern/bridge.h.md`, *bridge_seed_image*. |
| The full world of `joined` | It has as many types as its budget. The 64 types are of the plans, so their last id is 63. |
| The worlds of 63 systems or more in `levels` | They have 16 types in all. Their limits are the systems, the jobs and the modules. |

`refused` takes the tables past a word, with 260 of them, and `size` takes the entities past the pages of the index, with 10400.
A reference has 1 entry of its pool and 1 stamp, so no word ends there.

## The model

A model is code of the test that tells the end of a call without the code of Bridge. It reads no header of `src`.
A part compares the world with its model after each step, and names the first difference with its seed.

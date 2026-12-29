# .toolchain/tools/test.py

`test.py` builds the project with `build.py`, then runs the cases of `[test] cases`, which is `tests/cases` by default.

## Functions

| Function | Result |
| --- | --- |
| `environment(changes, values)` | Gives the environment of a command: `PYTHONUNBUFFERED` with the value `1`, then the changes of `env`. |
| `common_env(config)` | Gives `[test] env`, or an empty table. A value that is no text and no `false` stops the run: `[test] env: write a table of names, each with a text or false`. |
| `bound(kind, port)` | Binds a socket of a kind, TCP or UDP, on `127.0.0.1` and a port. It gives the bound port, or 0 if the system refuses the port. Port 0 asks the system for a free port. |
| `free_port()` | Gives a port of this machine that is free for TCP and for UDP. UDP gives a free port, and TCP must accept the same number. Else it tries again. |
| `started(argv, root, timeout, env, use)` | Starts a command with `started` of `signals.py`, with a limit of `.toolchain/docs/watch.py.md` that stops it after `timeout` seconds. `use` is the case, or nothing for a helper. |
| `waited(running, text)` | Reads the output until a line contains the text. It gives false if the output ends first. |
| `typed(running, text)` | Writes a text to the command. |
| `fed(running, text)` | Writes the text with `typed`, and closes the input. |
| `paced(running)` | Reads the output line by line. At each line `row <n>:`, which starts the answer to a row, it starts the limit again. |
| `ended(running, text, rows)` | Starts `fed` on a thread of its own, reads the output, and waits for the end of the command. With `rows`, it reads the output with `paced`. It gives the status and the output. It reads no output that a step closed. |
| `ordered(wanted, lines)` | Tells if the lines have each wanted line, in order. |
| `holding(path, text)` | Tells if a file is there and contains the text. |
| `same(path, said)` | Tells if a file is there and holds the same text as the output. |
| `holds(claims, lacks, code, said, values)` | Tells if each claim is true. |
| `claimed(claims, lacks, code, answer, values)` | Tells if each claim of a row is true on its answer, as *A table* tells. |
| `refusal_of(config)` | Gives the pattern of `[test] refusal`, or nothing. A value that is no text, or no regular expression, stops the run: `[test] refusal is a regular expression that matches a line of output that names a refusal`. |
| `named_of(claims, values)` | Gives the texts of `refused` of the claims, with the variables replaced. |
| `unclaimed(config, said, texts)` | Gives each refusal of the output that no text of `texts` names: *Refusals*. |
| `abnormal(code)` | Tells if a status is no normal end: a signal, or a number past 255, such as a crash of Windows. |
| `killed_by(code)` | Tells if a kill ended a command: the signal 1, 2, 9 or 15, or 129, 130, 137 or 143, as a shell gives. On Windows, a killed program ends with 1, which is also a normal end, so it finds no such kill. |
| `crashed(code, said)` | Tells if a status is a crash. That is a signal, 128 plus a signal of a crash, or a fault of Windows, such as `0xC0000005`. The status 3 is a crash if the output has a line `thread <n> panic: ` of the runtime of zig. A small negative number of Windows is no crash. |
| `crash_of(run)` | Gives the verdict `crashed: the program <name> ended with <status>` for the command or its helper, or nothing. Only a claim of the same `status` states a crash. For the command of a false variant, `crash = true` states it, and then an end with no crash gives `states a crash, and the program <name> ended with <status>`. |
| `end_claimed(claims, code)` | Tells if the case claims how its command ends, and the claim is true. |
| `no_result(claims, code, reached, rows, order)` | Gives the verdict of a table whose command a signal or a kill ended, or nothing: *A table*. `reached` is the count of the lines `row <n>:`. |
| `unended(claims)` | Gives the claims with no `status` and no `status_not`. |
| `answers_of(said, code)` | Cuts the output of a table at the lines `row <n>:` and `row <n> done`. It gives the text outside each answer, the answers, and the numbers of the lines `row <n>:`. An answer with no end, and each answer after it, goes to the text outside. With `abnormal`, so does the last answer. |
| `source_of(item, outputs, values)` | Gives the file of an artifact, or a file of the project. |
| `placed(use, outputs, values)` | Fills the `folders` of a case with `put`, and then writes its `files`. It removes a file first, so that it never writes into a linked file. It gives the stamp of each file that it linked. |
| `put(source, target, values)` | Places a file: a link to a file of the build folder, or else a copy. It removes the target first, and tells if it made a link. |
| `stamp(path)` | Gives the size and the time of the last write of a file, or nothing if it is not there. |
| `sources_of(item, outputs, values)` | Gives the files of 1 item of `folders`: the artifact or the file, or each file of the project that a pattern with `*` matches. It stops the run if a pattern matches no file. |
| `cleared(folder)` | Removes a folder with all its files, also a file that is read-only on Windows, such as an object of git. It changes the mode of no other file, so a link keeps the mode of its build output. |
| `renamed(source, target)` | Renames a file onto its target. On Windows, it renames with the POSIX semantics, so the rename succeeds while a program holds the target open with a share of the delete. If the file system refuses it, it renames with `os.replace`. |
| `scripted(running, script, outputs, values)` | Does the steps of a script. |
| `expanded_hold(hold, values)` | Gives the hold with the variables replaced in `file`, `call` and `until`: *The hold*. |
| `held(hold, values)` | Gives the text of a hold in `C23_FAIL`, or the empty text with no hold: *The hold*. |
| `hold_checked(hold, name, path, calls, values)` | Stops if the hold of the case `name` of the file `path` has a fault: *The hold*. |
| `made_false(case)` | Gives the false variant of a case. |
| `listed(use, name, path)` | Gives the list of faults of a case, or stops the run: *A list of faults*. |
| `faulted(case, path)` | Gives 1 case for each fault of the list `false` of a case, or the case. |
| `rows_faulted(case, path)` | Gives the case with 1 row for each fault of the list `false` of a row. |
| `loaded(root, path, broken)` | Gives the cases of a file. With `--break`, each fault of a list is a case or a row of its own. |
| `flipped_of(broken, at)` | Tells if the row `at` gets its false input. `broken` is a set of rows in a world of `masked`, else true or false for each row. |
| `typed_rows(use, broken, order, values)` | Gives the text that `test` writes to the command of a table. It is the input of each row of `order`, each on one line. A row that `flipped_of` names gets its false input. |
| `meant_of(use, broken, order, values)` | Gives the texts of `refused` of the false variant of a case, or of each row with its false input, with the variables replaced: *Refusals*. |
| `tried(config, values, outputs, where, case, broken, counted, failing, part, order)` | Runs one case. With `order`, the case is a table, and the command gets the inputs of its rows in that order. With `counted`, it sets the variable `C23_LEAKS` of the case. `failing` gives the variables and the artifacts of the run `fail`, or `None`. `part` is the part of the case, or `False`. |
| `graded(held, broken)` | Gives the verdict of claims that hold or not. With `broken`, the claims must fail. |
| `digests_differ(said, seeds)` | Tells if the output has a line `inputs: `, and each such line holds only digests, with 2 that differ. With `seeds`, the path of the file of the seeds, it also holds 1 digest for each seed. |
| `varied(held, broken, claims, said, seeds)` | Gives the verdict of `graded`. If a claim states `inputs`, claims that hold also need `digests_differ`, but not in a run that must fail. |
| `judged(config, group, broken, run)` | Gives the verdict of one run of a case. A run that `stopped` names fails. If a kill ended the command, not its helper, and the case does not claim that end, the verdict is `has no result: the command ended with <status>`, also with `--break`. With `--break`, a command that did not start fails too: *The commands that did not start*. A crash that the case does not state gives the verdict of `crash_of`. A refusal that no claim names fails it: *Refusals*. |
| `stopped(config, run)` | Gives why a run fails as a whole: it did not end in time, or it wrote into the build output. If both are true, the time comes first, so `test` finds the case in its list of those that a time limit ended. Else it gives nothing. |
| `answered(config, group, broken, run, rows, order)` | Gives the verdict of each row of a table from one run, as *A table* tells, and the refusals outside each answer. |
| `owned(found, tail, owner, flipped)` | `tail` is a refusal outside each answer, and the false rows whose `refused` names it. It gives the refusal to the row `owner`, if that row failed by its claim and does not name it. With no owner, it gives it to each such row of `flipped`. With `SELF`, each row that passed fails: *Refusals*. |
| `joined(founds, count)` | Gives one verdict for each row from the verdicts of the copies of a table, as *A table* tells. |
| `raced(config, values, outputs, group, where, case, broken, count, counted, failing, order)` | Runs `count` copies of a table at the same time, with the rows in `order`. It gives the verdict of each row, the output of the first copy that failed, and the refusals outside each answer. |
| `worlds_of(count, masks)` | Gives the sets of rows that get their false input in the worlds of a table: *The masks of a table*. |
| `culprit(world, shows, flipped)` | Gives the row of `flipped` whose false input alone makes `shows` true for the result of its world. It first runs the world with no false row, and gives `SELF` if `shows` is true there. Else it gives nothing if no 1 row does it: *The masks of a table*. |
| `losing(at)` | Gives the test of `culprit` for a world in which the row `at` fails. |
| `carrying(line)` | Gives the test of `culprit` for a world whose refusals outside each answer hold `line`. |
| `copies_of(case, copies)` | Gives 1 for a case with `alone = true`, and else `copies`. |
| `twins_of(rows, flipped)` | Gives, for each row, the row that runs for it in a world. A false row runs itself. For a true row, the first true row with the same input and claims runs. |
| `folded(run, rows, flipped, spared)` | Gives the rows of `twins_of` to `run`, but no row of `spared`. It gives each row the verdict of its twin: *The masks of a table*. |
| `spared_of(rows, flipped, met)` | Gives the true rows of a world that need no run: *The masks of a table*. It adds the pairs of the world to `met`. |
| `masked(config, values, outputs, group, where, case, copies, counted, failing)` | Runs the worlds of a table with `--break`, and gives the verdict of each row and the output of the first world that failed. |
| `lost_of(rows, row, guilty, flipped, world)` | Gives the verdict of the true row of `row`, a number and a verdict, that lost its answer or refused. It keeps the row `guilty` of the world if its false input alone does it. Else it calls `culprit`. With `SELF`, it gives the verdict of the row in the world with no false row. |
| `with_killed(found, shown, kept)` | Gives the verdicts of a table and the output to show. If a world has no result, each row that did not fail for its own reason gets that verdict. |
| `tabled(config, values, outputs, group, index, case, broken, copies, counted, failing)` | With `--break`, it gives the verdicts of `masked`. Else it runs the copies of a table in its order, and then the table in the reverse order. It gives the verdict of each row, and the output of the run that failed. |
| `verdict(config, values, outputs, group, index, case, broken, copies, counted, failing)` | Runs the copies of one case at the same time, and gives their verdict. |
| `masks_of(config)` | Gives `--masks`, else `[test] masks`, else 1. `all` gives 16. A value that is no count from 1 to 16 and not `all` stops the run: `[test] masks and --masks are a count from 1 to 16, or all`. |
| `refusals_checked(case, path)` | Stops if a text of `refused` of the case, of its false variant, of its helper or of a row is empty or blank: `<path>: the case <name> has a refused text that is empty, and an empty text names each line`. |
| `seeds_checked(case, path)` | Stops if `seeds` is not a list of 1 or more whole numbers from 0 to 2^63 - 1. It also stops if the `run` of the case does not hold `{seeds}`. A text other than the 2 `run` must not hold it: *Rule cases*. |
| `seeds_added(groups, count)` | Gives the groups with `count` random seeds after the fixed seeds of each rule case. |
| `seeds_file(values, group, index, case)` | Writes the seeds of a rule case into `<build>/tmp/seeds/<run>/<group>/<number>.txt`, and gives the variables with `{seeds}`, and the path. For another case, it gives the variables and nothing. |
| `swept(values, wrong)` | Removes `<build>/tmp/seeds/<run>` when `wrong` names no case. `main`, `measured` and `tallied` call it after `test`. |
| `seeded(path, named, ends, broken)` | For a rule case that failed, adds to the verdict the seeds that fail and the path of the file: *Rule cases*. |
| `uses_of(config, values, running)` | Gives the uses of each group of `running`, as *The uses* tells. It stops for each fault of *The uses*. |
| `test(config, values, outputs, groups, broken, said, copies, counted, failing, workers)` | Runs the cases of all the groups with `workers` threads, as *The workers* tells, and writes each verdict. With `said`, it writes `said.txt`. It gives the names of the cases that failed, and those of the cases that their time limit ended. |
| `whole(flag, late)` | Stops `--branches` or `--leaks` if `late` names a case that its time limit ended: *A changed run*. |
| `start_of(config)` | Gives `[test] thread_start`, or 60 seconds: `.toolchain/docs/watch.py.md`. Another value stops the run: `[test] thread_start is a count of seconds above 0`. |
| `slow_of(config)` | Gives `[test] slow`, or 10. A value below 0, or one that is no number, stops the run: `[test] slow is a count of seconds, 0 or more`. |
| `timed(slow, took, seconds)` | Writes the slowest cases, the line of each slow case, and the time of the run, as *The times* tells. |
| `lanes_of(jobs, uses)` | Gives the lanes of the cases. The cases of the groups with the same uses are 1 lane. Each case of a group with no use is 1 lane. |
| `one(config, values, outputs, group, index, case, broken, copies, counted, failing)` | Runs one case or table with the file of `seeds_file`. It gives the name, the verdict and the outputs of each case or row, after `seeded`. |
| `told(named, ends, broken)` | Writes the verdict of each case or row, and the output of a run that failed. |
| `probed_tree(args)` | Builds the tree of `--branches` with `changed`. |
| `counted_tree(args, phases)` | Builds the tree of `--leaks` with `changed`. `phases`, when given, times the preparation and the build. |
| `failing_of(args, config, values, groups, both)` | Builds the layer of `fail.py` if a case of the groups states `fail`, `sweep` or `hold`, and gives its outputs. With `both` or `--break`, it reads each case and its false variant, and else only what the true run names. |
| `untold(case)` | Gives a case with no false variant, also in its rows. |
| `trees_built(args, config, values)` | For `--build`: builds the tree of `fail` if a case of the groups of the run, or its false variant, needs it. With `--branches` and `--leaks`, it builds their trees too. It gives the text `, and the trees <names>`, or nothing. |
| `workers_of(args, config)` | Gives `--workers`, or `[test] workers`, or the count of the processors. It stops if the count is not 1 or more: `[test] workers and --workers are a count of 1 or more`. |
| `narrowed(case, texts)` | Gives a case whose name contains one of `texts`, or a table with only its rows whose name contains one of them, or nothing. |
| `chosen(groups, texts)` | Gives only the cases and the rows whose name contains one of `texts`. It stops for a text that no case of the groups has: `no case has <text> in its name`. |
| `owner(config, group)` | Gives the part of a group from `part_of` of `shared.py`, with a space before and after it, or `False`. |
| `chosen_groups(config, groups, args)` | Gives only the groups of the parts of `--part` and the groups of `--group`, as *Groups* tells, then only the cases of `-k`, with `chosen`. |
| `rowed(case, path)` | Checks the rows of a table, and stops at a fault: *A table*. |
| `ruled(path, cases)` | Stops for a group that breaks a rule of `[test] tables`: `docs/contributing/tests.md`, *Its own process*. |
| `groups_of(config, values, folder)` | Reads and checks the groups of a folder: `tests/cases`, or `.toolchain/tests/cases` of the repository `mc23t`. |
| `strings(item)` | Gives each text in a value of a case: a text, a table or a list. |
| `stem(text)` | Gives the file name of a path, with no `{exe}` and no `.exe`. |
| `needed_only(config, values, uses, shipped)` | Gives the configuration with only the artifacts that `uses` names, each artifact that is no program and no archive, and what they name. A use names an artifact by the name of its file or by the name of the artifact. A program can load a library or read a file with no name in a case, so these stay. With `shipped`, it keeps each shipped program and archive. |
| `cases_of(config, values, args)` | Gives each case of the groups that the run picks. |
| `changed(args, run, write, prepared, uses, phases)` | Does the steps of a changed run, as *A changed run* tells. It gives the config, the variables, what `write` gave, the artifacts and the groups. With `phases`, it says the time of the steps 1 and 4. Else it writes `the build of the <run> tree took <seconds> s`. |
| `scoped(args, entries, key, names)` | Gives the exemptions whose `key` matches one of the names, with `*`. With no `--part` and no `--group`, it gives all the exemptions. |
| `measured(args)` | Runs the command `test --branches`, as *The branches* tells. |
| `tallied(args)` | Runs the command `test --leaks`, as *The leaks* tells. |
| `given(args)` | Keeps `--masks` and `--seeds`, and stops for a wrong option: *main*. |
| `built_of(args)` | Builds what the run needs, and gives the config, the variables and the artifacts. With `--build`, it builds each artifact. Without it, it builds only what the picked cases need, and each shipped program. |
| `options()` | Reads the options of the command `test`, with `arguments` of `shared.py`. `-k` can come more than 1 time. |
| `main()` | Runs the command `test`. |

## main

With `--leaks`, `main` runs `tallied`, and nothing else. With `--branches`, it runs `measured`, and nothing else.
Else `main` does these steps:

1. It builds with `build`, which stops if the target does not run on this machine, and writes `the build took <seconds> s`. With `--toolchain`, it only calls `prepared` of `build.py`, and builds nothing.
   With `--toolchain`, the configuration has each target of `.toolchain/toolchain.toml`, so a test of the toolchain runs on each target.

   It builds only what the picked cases use. It skips each test program that no picked case names.
   A module or a library stays with what it links or reads: a scan at run time can find it.
   With `--build`, it builds each artifact. The tree of the faults, `build/fail`, builds by the same rule for the cases with `fail`, `sweep` or `hold`.
2. It stops if an artifact is not linked: `the cases need what is linked: <names>`.
   With `--build`, it then builds the trees of `trees_built`, writes `built <count> artifacts`, and ends.
   The line ends with `, and the trees <names>`, for example `, and the trees fail, branches`, when it built a tree. Thus a project can prove that each artifact builds, the test ones too, with no case.
   `--build` stops with `--toolchain` or `--break`: `--build builds each artifact and runs no case: it takes no --toolchain or --break`.
3. It reads the groups of `[test] cases` (the default is `tests/cases`). With `--toolchain`, it reads `.toolchain/tests/cases` of the repository `mc23t`.
4. If there is no case, it writes `no case: <folder> holds no case`, and ends.
5. With `--part`, it keeps only the groups of the named parts. With `--group`, it keeps only the named groups. With `-k`, it keeps only the cases whose name contains the text.
   `-k` picks only in the groups that `--part` and `--group` keep. A text that no case of these groups has stops the run.

   `-k` never adds a group. Thus a run that names its groups never runs more than these groups, and a hold keeps its cap.
   `-k` can come more than 1 time: a case is picked if its name contains one of the texts. Thus 1 run picks the cases of many texts, and pays the build and the trees 1 time.
   With `--seeds`, it adds the random seeds to each rule case: *Rule cases*.
6. If a case states `fail` or `sweep`, it makes the run `fail`: *A changed run*, with `failed` of `fail.py`.
7. It runs the groups, one time for each round of `--rounds`. Before each round of 2 rounds or more, it writes `round <n> of <rounds>`.
8. With no `--break`, `--toolchain`, `-k`, `--part` or `--group`, it checks the messages of the code with `checked` of `said.py`.

With `--break`, the false variant of a case tells if the case states `fail` or `sweep` at step 6.
The number of copies is `--copies`, or `[test] copies`. If neither gives it, `main` stops: `.toolchain/project.toml: write [test] copies`.
With `--break`, it is `--copies` or 1. The copies look for cases that disturb each other, and a false variant only has to fail.
The number of workers is `--workers`, or `[test] workers`, or the count of the processors: *The workers*.

`main` stops at step 7 if a case failed. Thus step 8 runs only if each case passed.
`.toolchain/docs/said.py.md` gives the checks of step 8.

`.toolchain/docs/workflows.py.md`, *The workflows*, tells which workflow runs the cases of the toolchain on each target.

The message of step 1 is `<target> does not run here: build it, and test it where it runs`.
With `--build`, step 1 takes a target that does not run here. The build and the trees run, and no case runs.
After step 1, `main` reads `[test] masks` with `masks_of` and `[test] refusal` with `refusal_of`. So a wrong value stops each run, also a run with no `--break`.

Before step 1, `given` stops for these options:

- `--masks` with no `--break`: `--masks sets the worlds of the tables of --break: give --break too`.
- `--seeds` with `--break`, `--branches`, `--leaks` or `--build`: `--seeds adds seeds to a run of the cases: it takes no --break, --branches, --leaks or --build`.
- `--seeds` with a count that is not from 1 to 100000: `--seeds is a count of seeds from 1 to 100000`.

## Groups

`groups_of` reads each file `**.toml` of its folder, in the order of the paths.
The name of a group is the path of its file in `tests/cases`, without `.toml`.

A group is in a part if its name is the folder of the part, or begins with the folder and a slash.
The folder of a part is its key `folder`: `.toolchain/docs/project.toml.md`, *[parts]*.
`picked` stops if no group is in the named parts: `no case group is in the parts <parts>`.

`--group <group>` names one group, and the option can be given more than one time. `picked` stops if a named group is not there: `no case group <group>`.
A group can state the code that it tests: `.toolchain/docs/scope.py.md`, *The code of a group*.

A file with no case gives no group.
`groups_of` stops if a case:

- has a key that a case does not have, or its false variant or its helper has such a key,
- holds a step or a value of `ignore` that `allowed` of `signals.py` refuses, also in its false variant: `.toolchain/docs/signals.py.md`, *The checks*,
- claims nothing: `<path>: the case <name> claims nothing`,
- states `crash` in its false variant with a value that is not true or false: `<path>: the false variant of the case <name> states crash, and it must be true or false`,
- has no false variant: `<path>: the case <name> has no false variant`,
- states a `process` that is no reason: `<path>: the case <name> states the process <word>, and a process is status, signal, helper, command, state, script`,
- states the process `script` with no key `script` and no key `stdin`: `<path>: the case <name> states the process script, and it has no script and no stdin`,
- states a call in `fail`, also in its false variant, that `listed` of `fail.py` does not give: `<path>: the case <name> makes <call> fail, and [fail.calls] does not list it`,
- states such a call whose value is the empty text: `<path>: the case <name> makes <call> fail, and <call> gives no result, so no case can make it fail`,
- states a `hold` that `hold_checked` refuses, also in its false variant: *The hold*,
- states `seeds` that is not a list of 1 or more whole numbers from 0 to 2^63 - 1: `<path>: the case <name> states seeds, and seeds is a list of 1 or more whole numbers from 0 to 2^63 - 1`,
- states `seeds`, and its run does not hold `{seeds}`: `<path>: the case <name> states seeds, and its run does not hold {seeds}`,
- holds `{seeds}` in a text other than its `run` and the `run` of its false variant: `<path>: the case <name> holds {seeds} outside its run and the run of its false variant`,
- states `systems` that is not a list of 1 or more systems of the targets: `<path>: the case <name> states systems <list>, and each must be the system of a target: <systems>`.

With `tables = true` in `[test]`, `groups_of` then gives the cases of each file to `ruled`.

Then `groups_of` keeps only the cases with no `systems`, or whose `systems` holds the `system` of the target. If it leaves a case out, it writes `<group>: <n> cases for another system: <names>`.
So a case that it leaves out runs in no run of `test`, also with `--branches` or `--leaks`.

## A case

`tried` runs one case:

1. It empties the folder of the case, `<out>/cases/<group>/<number>`, or `<out>/cases/<group>/<number>/<copy>` for a copy, with `cleared`.
2. It adds the variable `{case}`. If a text of the case holds `{port}`, it adds `{port}` too: a new free port. A rule case also gets `{seeds}`: *Rule cases*.
3. With `--break`, it uses the false variant of the case.
4. It writes the files, and fills the folders of the case.
5. If the case has a helper, it starts the helper, and waits for its text `wait`.
6. It starts the command, and does the steps of the script.
7. It writes `stdin` to the command, and waits for the end of the command.
8. If the case has a helper, it writes `stdin` of the helper, and waits for the end of the helper.

A case that holds no `{port}` gets no port. In such a case, a value of `[variables]` that holds `{port}` stops `test`: `no variable {port} for <text>`.

With `counted`, the command and the helper get the variable `C23_LEAKS`: the path of the folder of the case, with `.leaks` added.
The environment of the command and of its helper is the one of `test`, with the changes of `[test] env`, then the changes of the case. So the `env` of a case replaces a variable of `[test] env`.
If the case states `fail` or `hold`, the command gets the variable `C23_FAIL`: `.toolchain/docs/fail.py.md`, *The layer*. Else `tried` removes `C23_FAIL` from the environment of the command.

A case that states `fail`, `sweep` or `hold` also gives the command `C23_FAIL_PART`, the part that `owner` gives for the group of the case. With no such part, `tried` removes `C23_FAIL_PART` too.
A case that states `fail_parts` gives the parts that it names in place of its own: `.toolchain/docs/fail.py.md`, *The layer*.
`groups_of` stops if `fail_parts` is empty or names no part of the project: `<file>: the case <name> states fail_parts <names>, and each must name a part of the project`.
With `failing`, a case that states `fail`, `sweep` or `hold` runs on the build of the run `fail`. Its folder, its `{out}` and its artifacts are those of that run.

A case that states `hold` makes 1 call of 1 file wait until another call has run a number of times: `.toolchain/docs/fail.py.md`, *The hold*.
`held` gives its part of `C23_FAIL`.

`tried` runs each command in the root, with a timer of `[test] timeout` seconds. For a table, the timer starts again at each answer: the time is for one row.
The timer stops a command that does not end in time.
`placed` and the steps `put` copy each file with its permissions. Thus a copy of a program can run on Linux and on macOS.

`placed` links each file of the build folder, for example an artifact or a fetched program, in place of a copy. A link is the same file, so it keeps the permissions too.
On Windows, a new copy of a program costs a scan of the antivirus at its first load. A link costs no copy and no new scan.
If the system refuses a link, for example across 2 disks, `placed` copies the file.

A link shares its bytes with the build output. A case that opens a placed file for a write changes the output for each later case. A replace by a rename is safe.
So `tried` takes the stamp of each linked file again when the case ends. If a stamp changed, the case fails: `wrote into the build output <paths>`.

The step `put` of a script copies its file to `<case>.put`, beside the folder of the case, and then renames the copy onto its target.

A rename does not write into the old file, so a put never writes into a linked file.
On Windows, `renamed` uses the POSIX semantics, so a put also replaces a file that the program holds open, if its handle shares the delete.

`made_false` makes the false variant: the keys of `false` replace the keys of the case.
For `files` and for `folders`, each path of `false` replaces only that path.

### A list of faults

`false` of a case can be a list of tables. Each table is 1 fault: a `name`, the keys that it changes, and `systems` if only some systems have it.
`false` of a row can be a list of inputs. Each input is 1 fault.

A true run takes the case or the row 1 time. `--break` takes it 1 time for each fault, and each fault must break the claims.
The name of such a run is `<name>, by the fault <fault>`, so the report names the fault that breaks nothing.

An empty list, a fault with no name or with no change, and 2 faults with 1 name stop the run:
`<path>: the case <name> states a list of faults, and each fault is a table with a name of its own and a change`, or
`<path>: the row <name> states a list of faults, and each fault is an input of its own`.

## The hold

The key `hold` of a case is a table with exactly 5 keys:

| Key | Value |
| --- | --- |
| `file` | The C file of the project, from its root, whose call waits. |
| `call` | The function whose call waits. `[fail.calls]` lists it. |
| `at` | The number of the call in `file` that waits, 1 or more. |
| `until` | The function whose calls release the wait, in any file of the layer. `[fail.calls]` lists it. |
| `times` | The count of the calls of `until` that releases the wait, 1 or more. |

`file`, `call` and `until` can hold variables, for example a value of the target: `docs/contributing/tests.md`, *Variables*. So 1 case can hold a different file or call on each system. `hold_checked` checks the texts after it replaces the variables.

`hold_checked` stops `test` with the file and the name of the case if:

- the hold has another set of keys: `the case <name> states hold, and a hold has exactly the keys file, call, at, until and times`,
- `call` or `until` is not listed: `the case <name> holds at <key> <function>, and [fail.calls] does not list it`,
- `file` is not a C file of the project, or holds a space: `the case <name> holds in <file>, and the file of a hold is a C file of the project`,
- `at` or `times` is not a count of 1 or more: `the case <name> states the hold <key> <value>, and it is a count of 1 or more`.

## A table

A case with `rows` is a table. `docs/contributing/tests.md`, *Tables*, gives its rules.

`rowed` stops for a table that it cannot run:

| Fault | Message |
| --- | --- |
| The table has no `claims`. | `<file>: the case <name> claims nothing` |
| The table has a key `false`, `stdin` or `script`. | `<file>: the table <name> has rows, and a table has no key <key>` |
| `rows` is empty. | `<file>: the table <name> has no row` |
| A row has a key that no row has. | `<file>: a row has no key <key>` |
| A row has no `name`, `in`, `claims` or `false`. | `<file>: a row of the table <name> has no key <key>` |
| A row claims a thing of the whole run, such as `status`. | `<file>: a claim of a row has no key <key>` |
| A row has no claim. | `<file>: the row <name> claims nothing` |

`tabled` runs the command with `raced` and `tried`. `tried` writes the inputs with `typed_rows`.

`answered` cuts the output with `answers_of`. An answer is the text between a line `row <n>:` and the line `row <n> done`. A text outside each answer is no answer.
An answer with no end line is no answer. When the command ends with `abnormal`, the last answer is no answer too.

`claimed` judges the claims of a row on its answer with `holds`. The answer has no line end after its last line.
For the claim `output`, `claimed` adds that line end, and compares the answer with the text of the file. Thus the file of a row is the lines of its answer, each with its line end.
`answered` gives each row its verdict:

| The run | The verdict of a row | The row |
| --- | --- | --- |
| A row does not answer in time, or the command does not end in time after its last answer. | `did not end in <timeout> seconds` | fails |
| The command gave more answers than the table has rows. | `is one of <rows> rows, and the command gave <answers> answers` | fails |
| The numbers of the lines `row <n>:` are not 1, 2, 3 and on. | `is in a run whose answers are not row 1: to row <n>: in order` | fails |
| A signal or a kill ended the command, and the case does not claim that status. | `has no result: the command ended with <status> at row <n> of <rows>, <name>` | 1 verdict for the table |
| A claim of the case is false. | `is in a run that differs` | fails |
| The command crashed after its last answer. | `crashed: the program <name> ended with <status>` | fails |
| The command crashed before its last answer, and it is the first row with no answer. | `has no answer: crashed: the program <name> ended with <status>` | fails |
| The command gave no answer to the row, and it is the first such row. | `has no answer: the command ended at this row` | fails |
| The command gave no answer to the row. | `has no answer` | fails |
| The command answered the row. | The verdict of its claims on its answer, as *Verdicts* tells. | as for a case |

A crash before the last answer makes the claim of the status false by itself. `answered` then leaves out that claim, so each row with an answer keeps its own verdict.

A signal or a kill is a status of `abnormal`, or 129, 130, 137 or 143, as a shell gives. The end says nothing about the claims of the rows.
Thus `test` writes 1 line with the name of the table, and counts that line as 1 case that fails. A row that fails for its own reason, in a different copy or world, has a line too. The line names the last row that the command reached. Before the first row, it ends with `before row 1`.

With `--break`, `with_killed` gives that verdict if a world has it. A false input that ends the command is then in the row that the line names.

`raced` runs the copies of a table at the same time, in threads, as `verdict` does for a case.
The number of copies is `[test] copies` or `--copies`, or one copy if the table has `alone = true`.
The folder of a copy is `<number>/<copy>`. A row passes only if it passes in each copy.
If a row fails in copies, `joined` gives it the verdict of the first copy in which it failed.
That verdict ends with `in <failed> of <copies> copies`.

`tabled` runs a table of 2 rows or more a second time, with the rows in the reverse order. That run has one copy.
It does so only if each row passed, in a run with no `--break` that counts no leaks.
The second run has the folder `<number>/reverse`.
A row that fails then gets ` in the reverse order` after its verdict, and the table shows the output of that run.

`test` counts each row as a case. `narrowed` keeps the rows of `-k`.

### The masks of a table

With `--break`, `tabled` gives the table to `masked`. `masked` runs the table in each world of `worlds_of`, with `raced`.
In a world, `flipped_of` gives the false input to the rows of the world, and the true input to the other rows.
`answered` then judges a row of the world as a false variant, and each other row as a true case.

`worlds_of` splits the rows by the bits of their numbers. For each bit, 1 world holds the rows where the bit is 0, and 1 world holds the rest.
The count of bits is `masks_of`, but at most the bits of the number of the last row. A table of 1 row has 1 world.
With 16 bits, 2 rows that differ in any bit of their numbers run apart in 1 world or more: `--masks all`.

A row passes only if it passes in each world. When a true row fails with `differs` or `has no answer`, `culprit` looks for the cause.
First it runs the world with no false row. If the row fails there too, the row fails by itself, with its verdict of that world.
Else it runs the world again with half of the false rows. It keeps the half that still takes the answer, until 1 row is left.

Then the verdict is `loses its true lines in the world where the row "<row>" runs its false input`.
When no 1 row alone takes the answer, the verdict names each false row of the world: `loses its true lines in the world where the rows <rows> run their false input`.
A true row with a refusal in its answer gets the same search. Its verdict starts with `refuses` in place of `loses its true lines`.

`folded` gives the false rows of a world first, and then the true rows. Thus each false row can disturb each true row, also one that stands in front of it in the table.
Rows can have the same true input and the same claims, for example the rows of 1 list of faults. Then a world gives that true input 1 time, and each of these rows gets its verdict.

A world shows if a false row disturbs a true input. It needs to show that only 1 time for each pair of a false row and a true input.
So `spared_of` leaves out a true input that ran before with each false row of the world. Each false row still runs in each of its worlds.
For example, a table of 1 list of 35 faults has 12 worlds, and its true input runs in 2 of them.
A world of `culprit` leaves out nothing.

The folder of a world is `<number>/world_<n>`. A run of `culprit` is a world too.
`masked` keeps the verdicts of each world by its set of rows, so no world runs 2 times.
`masked` calls `culprit` once for the first lost row of a world. `lost_of` takes that row for each other lost row whose answer it also takes.

## Verdicts

`verdict` runs the copies of a case at the same time, in threads: `[test] copies` or `--copies` copies, or one copy if the case has `alone = true`.
`judged` gives the verdict of each copy. It adds the `lacks` of each rule to the claims, but not the rules that exempt the group.
The case passes only if each copy passes. If copies fail, the verdict of the first copy that failed ends with `in <failed> of <copies> copies`.

| Run | The claims | Verdict | The case |
| --- | --- | --- | --- |
| `test` | true | `as written` | passes |
| `test` | false | `differs` | fails |
| `test --break` | false | `fails, as it must` | passes |
| `test --break` | true | `still as written` | fails |
| both | a command does not end in time | `did not end in <timeout> seconds` | fails |
| `test` | a refusal that no claim names | `refused, and no claim names it: <line>` | fails |
| `test --break` | false, and a refusal that no claim names | `fails only by a refusal, not by its claim: <line>` | fails |
| `test --break` | a command that did not start: *The commands that did not start* | `proves no claim: a command did not start, and ended with <status>` | fails |
| `test --break` | false, and a command that wrote nothing and ended with a status other than 0, with no `crash = true` | `proves no claim: the command ended with <status> and wrote nothing` | fails |

`test` writes `<case>: <verdict>` for each case. With `--break`, it writes `<case>, made false: <verdict>`.
For a case that fails, it writes the status and the output of each command.
For a case that passes, it writes only the lines of the output with `: not claimed: `, each one 1 time.
A program writes such a line for a claim that this target or this build cannot make, so the log shows it.
After each group, it writes the number of its cases and the number of the cases that passed.

In a run with no `--break`, `--toolchain`, `-k`, `--part` or `--group`, `test` then writes `<out>/said.txt`.
The file holds the output of each command and of each helper, in the order of the cases.
`said.py` reads it. A run with `--break` writes no `said.txt`, because a false variant does not run as the project runs.
If a case failed, `test` stops with the names of the cases that failed, after it writes `said.txt`.

## Claims

`holds` tells if each claim of a case is true. It replaces the variables in each text of the claims.
The output of a command is what it writes to its output and to its errors, without the carriage returns.
A claim `line` compares full lines. A claim `order` ignores the spaces at the start and at the end of a line.
A claim `refused` holds as a claim `has` does.

### The commands that did not start

`unstarted` tells if the end or the output of a command says that it did not start.
`UNSTARTED_ENDS` holds 126 and 127 of a shell, and the 3 ends of Windows for a library that is not there or not right.
`UNSTARTED` matches the texts of Linux and macOS for a shared library that is not there, and that of Python for such a script.
A text counts only if the status is not 0. With `--break`, such a command proves nothing, also if the case has `crash = true`.

### Refusals

`judged` gives the output of the run to `unclaimed`, with the texts of `refused` of the claims and of `meant_of`.
`unclaimed` gives each line that the pattern of `refusal_of` matches, and that no such text names, as `docs/contributing/tests.md`, *Refusals* tells.
`answered` gives each answer to `unclaimed` with the texts of the table, of its row, and of the false input of that row.
It also gives the text outside each answer and the output of the helper to `unclaimed`, with the texts of the table. `masked` gives each line of the result to `culprit` and `owned` on its own.

| Run | Verdict |
| --- | --- |
| A case with such a line, in a run with no `--break` | `refused, and no claim names it: <line>` |
| Each row of a table with such a line, in a run with no `--break` | `is in a run that refused, and no claim names it: <line>` |
| A false variant whose claims are false and whose output has such a line | `fails only by a refusal, not by its claim: <line>` |
| A row with its false input whose claims are false, with such a line in its answer | `fails only by a refusal, not by its claim: <line>` |
| A row with its true input in a world of `--break`, with such a line in its answer | `refused, and no claim names it: <line>` |
| The false row that `culprit` finds for such a line outside each answer | `fails only by a refusal, not by its claim: <line>` |
| Each row, when such a line outside each answer comes also in the world with no false row | `refused, and no claim names it: <line>` |

A verdict of a run that did not end in time, or that wrote into the build output, comes first.

## Rule cases

A case with `seeds` is a rule case: `docs/contributing/tests.md`, *Rule cases*. `seeds_checked` checks the key when `groups_of` reads the case.
`one` writes the seeds with `seeds_file`, and `tried` gives the path in `{seeds}`. All copies of a case read 1 file.
With `--seeds <count>`, `seeds_added` adds that count of random seeds after the fixed seeds, in each run with no `--break`.
`seeds_added` stops if no case of the run states `seeds`: `--seeds adds seeds to the rule cases, and no case of the run states seeds`.

When a rule case fails in a run with no `--break`, `seeded` reads each line `seed <n>: ` of its output.
The verdict then ends with `: the seeds that fail are <seeds>: write them in the seeds of the case`.
With no such line, it ends with `, and no line seed <n>: names the seed of the fault`.
Then it ends with `; the seeds of the run are in <path>`, and the file stays.

The path is `<build>/tmp/seeds/<run>/<group>/<number>.txt`. `<run>` is `RUN`: the date, the time, the process of the run and 8 random hex digits. `swept` removes the folder of the run only when each case passes.

## A changed run

`test --branches`, `test --leaks` and the run `fail` of `test` run cases on a changed copy of the code. `changed` does their shared steps:

1. It does the steps 1 to 10 of a build with `ready` of `build.py`, or it takes `prepared`.
2. It sets the output folder of the target to `<build>/<run>/<target>`.
3. It writes the changed copies of the sources, with the function `write` of the run. With `--part`, `write` gets only the named parts.
   With `uses`, `write` gets the configuration with the key `dumped`: the configuration of `needed_only` for the uses. Thus the dump phase of the run makes only the trees of the artifacts that the picked cases need.
   `settled` of `rewrite.py` then moves into the tree only the copies that changed.
4. It builds the artifacts from these copies, with `made` of `build.py`.
5. It stops if an artifact is not linked, as step 2 of *main* tells.
6. It reads the groups of `tests/cases`, and keeps the groups and the cases that `picked` gives.

At step 3, `kept` of `build.py` gives `write` the artifacts of the named parts only. Thus the probes, the counts and the layers are only in their sources.
The scope of `fail` does not come from this step: each layer refuses calls only for the cases of its parts.
The parts of their `uses` are built from their own sources, at step 4.

`ready` stops at step 1 if the target does not run on this machine.
In `test --branches` and in `test --leaks`, each case runs one time. A case that fails does not stop the run, and its verdict is only for information.

A case that `[test] timeout` ends is different. It runs only a part of the code, so a report would name branches that the whole case reaches.
The run then ends after the last case, with status 1 and no report:
`<option>: no report, because a case that its time limit ends runs only a part of the code: <cases>`.

The run `fail` gives `prepared`: the configuration and the variables of step 1 of *main*. Thus `test` prepares the build one time, and `main` judges the cases.

## The branches

`measured` does these steps:

1. It stops with one of these options: `--break`, `--toolchain`, `--copies` or `--rounds`.
2. It does the steps of *A changed run*, with the run `branches` and `probed` of `branches.py`.
3. It writes `<build>/branches/<target>/hits.bin` with a byte 0 for each outcome. The variable `C23_BRANCHES` names it.
4. It runs each case one time, and writes its verdict.
5. It writes the report, with `reported` of `branches.py`, or it stops with `whole`.

With `--part`, step 2 gives the named parts to `probed`, so only their files get probes: `.toolchain/docs/branches.py.md`, *The files of the named parts*.

With `--group`, step 2 gives `claimed` of `scope.py` to `probed`: `.toolchain/docs/branches.py.md`, *The files of the named groups*.
Step 5 then first writes `branches: measured the code of the groups <groups>`.

Step 5 then reads only the exemptions whose `path` matches a file with probes, with `scoped`. Thus an exemption of a different part is no fault.
The message of step 1 is `--branches runs each case one time: it takes no --break, --toolchain, --copies or --rounds`.
`.toolchain/docs/branches.py.md` tells what the probes measure, and what the report contains.

## The leaks

`tallied` does these steps:

1. It stops with one of these options: `--break`, `--toolchain`, `--copies`, `--rounds` or `--branches`.
2. It does the steps of *A changed run*, with the run `leaks` and `counted` of `leaks.py`.
3. It empties the folder `<build>/leaks/<target>/cases`.
4. It runs each case one time with `counted`, and writes its verdict. Each case gets its own file of lines.
5. It writes the report, with `reported` of `leaks.py`, or it stops with `whole`.

With `--part`, step 5 reads only the exemptions whose `case` matches a case of the run, with `scoped`. Thus an exemption of a different part is no fault.
The message of step 1 is `--leaks runs each case one time: it takes no --break, --toolchain, --copies, --rounds or --branches`.
`.toolchain/docs/leaks.py.md` tells what the run counts, and what the report contains.

The pass says where its time goes, with `Phases` of `shared.py`. Each phase has its own line, in this order:

- `the leaks pass: the preparation took <seconds> s`: step 1 of *A changed run*. `ready` reads the configuration, checks the fetched sources and finds the tools. Then it takes the dependencies, and the `make` of a dependency can build;
- `the leaks pass: the trees took <seconds> s`: the syntax trees of `counted`;
- `the leaks pass: the rewrite took <seconds> s`: the copies and the counts of `counted`;
- `the leaks pass: the build of the counted tree took <seconds> s`: step 4 of *A changed run*;
- `the leaks pass: the cases took <seconds> s`: the steps 5 and 6 of *A changed run*, then the steps 3 and 4 of this list. Thus it also counts the list of the groups, with `groups_of` and `picked`;
- `the leaks pass: the report took <seconds> s`: step 5 of this list. The line comes also when the report stops the run.

The rule `trees` of `tests/shared/drawn.py` runs the pass with each phase made empty, and stops it at a drawn phase. The pass must tell each phase that ended, and the report also when it stops the run.

## The workers

`test` runs the cases of all the groups in a pool of threads. The number of threads is the number of workers.

The cases of the groups with the same uses are 1 lane, which runs its cases one after the other. Each case of a group with no use is a lane of its own.
A worker runs 1 lane at a time. Thus the cases of the groups with no use run at the same time.
The cases of 1 lane hold only 1 worker, also when they wait for a use.

Each case takes the locks of the uses of its group: *The uses*. Thus 2 lanes that share a use take turns, for example `gpu` and `gpu display`.

`test` writes the verdicts in the order of the groups, and of the cases in each group. It writes the line of a group after its last case.
Thus the output of a run with many workers has the same lines in the same order as a run with 1 worker.
With `--workers 1`, the cases run one after the other.

A case takes 1 seat for each of its copies, in the `Seats` of `shared.py`. There are as many seats as workers. A case starts when 1 seat is free, also if it needs more.
Thus about as many programs run at the same time as there are workers: at most `copies` - 1 more. The copies of 1 case still run together.

Each case also waits for room, in a `Room` of `shared.py`.
It starts only when `free_memory` gives at least `[test] memory_floor`, or when no other case of the run runs. Thus the workers never take the last memory of the machine, also when another run holds it. A case still starts alone, so a run always ends.
With no measure of the memory, on a system that none of these 3 reads covers, a case does not wait.

A case can share a thing of the machine that no use names, for example the clipboard. It can then fail when another case runs at the same time. Such a case gets a use.

## The times

`test` measures the time of each case, from its start to its verdict, with the wait for a seat, a use and room left out. A table is 1 case.
After the line of each group, it writes `<group>: its cases took <seconds> s`, the sum of the times of its cases. With many workers, this sum can be more than the time that the group took.
After the last group, it writes:

1. `the <count> slowest cases:`, then 1 line `  <seconds> s <group>: <name>` for each of the 10 slowest cases, the slowest first. A run with less than 10 cases lists each case.
2. `a slow case: <group>: <name> took <seconds> s, above [test] slow of <slow> s` for each case that took more than `[test] slow`. The default is 10 seconds.
3. `the run of the cases took <seconds> s`, from the start of the first case to the verdict of the last.

Thus each run of CI shows the cases that make it slow, and a new slow case shows at once.

## The uses

A use is a resource of the machine that 2 runs must not share at the same time, for example the GPU or the display.
`[test] uses` of `.toolchain/project.toml` maps the name of each use to patterns of paths of the code.
A group has a use when it tests a file that a pattern of the use matches.
A group of the whole with no `code` has each use.
The rule of a tested file is the rule of `tests` of `scope.py`: `.toolchain/docs/scope.py.md`, *The code of a group*.

Before each case, `test` takes the lock of each use of its group, in the order of the names. It gives them back after the case. `locks.py` holds the locks: `.toolchain/docs/locks.py.md`.
Thus the runs of 2 worktrees go on at the same time. Only the cases of the groups that share a use take turns.
All runs of the machine share the locks: `.toolchain/docs/locks.py.md`.

While a group waits, `test` writes `<group>: waits for the use <name>, which another run holds`.

`test` stops for each of these faults of `[test] uses`:

- `[test] uses: write a table of the uses`: `uses` is not a table.
- `[test] uses: <name> is not a name of letters, digits, _ and -`: the name of a use is also the name of its file.
- `[test] uses: <name> is a list of patterns`: the value of a use is not a list of texts.
- `[test] uses: <name> has no pattern`: the list is empty.
- `[test] uses: <pattern> matches no file`: no file of the code, of `.toolchain/config`, `.toolchain/tools` or `.toolchain/runtime`, and no file of the project, such as `.toolchain/project.toml`, matches the pattern.

# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import contextlib
import hashlib
import importlib
import io
import random
import sys
import types
from pathlib import Path

# The dump rule. Each seed draws a project of 2 parts: programs with sources from 1 pool, 1 library, and 1 archive that
# 1 program links. It draws the programs that the picked cases run. changed of test.py, with the uses of the picked cases, gives the configuration
# to write, which gives it to dump_jobs of rewrite.py. The rule: the jobs dump each source of the picked programs and
# of each artifact that is no program and no archive, and no other source. An archive counts if a picked program links it. Each job has the parts of each artifact of the whole
# project that compiles its source. build.made and settled of rewrite.py are stubs, so nothing compiles.
# Each seed also forces 2 programs that no case runs: 1 with a source of its own, and 1 of the other part with a
# source of a picked program. The rule counts its reach: the sources that it drops, and the parts that come from a
# program that no case runs.
# The pick rule. Each seed draws groups of cases and tables, and 8 runs of options: only -k, only --group, or both.
# Each -k is a word of a name, or the mark c<n> of 1 case. With --group, the -k comes from a name of a named group.
# options of test.py reads the command line, and chosen_groups picks the cases. The rule: --group keeps only the
# named groups. In them, a case is picked whole if its name holds a -k. Else a table keeps the rows whose name holds
# a -k. With no -k, each case of the kept groups stays. The order of the groups and of the cases stays. A -k that no
# name of the kept groups holds stops the run: no case has <text> in its name.
# Each seed also forces 1 run with 2 named groups and a -k from each, and the same run with the -k none too.
# The rule counts its reach: the picks that only a later -k makes, the names outside the named groups that a -k
# holds, and the runs with none.
# The build rule. On the project of the dump rule, it gives the uses of the picked cases to changed of test.py, and
# their -k to built_of of test.py. build.made is a stub that keeps the names of the artifacts that it gets. The rule:
# changed builds each picked program, the archive that it links, each other artifact that is no program, and no more.
# built_of also builds each program and archive with no test = true. failing_of gives it the uses: a program that only
# the false variant runs is one of them with --break, and else not. Each seed forces the picked program pt of the kind tool, whose file is
# t_pt, and its case runs pt by the name of the artifact. It also forces the program pd with test = true, which no
# case runs, and the file pd, which is not a program and thus always builds. The rule counts its reach: the
# artifacts that changed drops, the shipped programs that only built_of keeps, the cases that name their program by
# the name of the artifact, and the files with the name of a dropped program.
# Each line of the input names a mode. kept runs the 3 rules on the tools as they are. Each other mode cuts 1 part.
# whole makes changed give write the whole configuration, as it did. parts makes dump_jobs take the parts from the
# narrower configuration only. first makes chosen read only the first -k. stored makes -k keep only its last value,
# as it did. wide makes -k pick in each group, also with --group. quiet stops for no -k that no name holds. made
# makes changed build each artifact, as it did. every makes built_of build each artifact. unshipped makes built_of
# drop the shipped programs. stem finds an artifact only by the name of its file. twin keeps each artifact with the
# file name of an artifact that is not a program, as it did, so it also keeps the dropped program pd. archive keeps each
# archive, as it did. told makes failing_of give the names of the false variant to each run, as it did.
TARGETS = '["x86_64-linux-gnu", "aarch64-linux-gnu", "aarch64-macos", "x86_64-windows-gnu", ' \
          '"aarch64-windows-gnu"]'
PARTS = '[parts.a]\nname = "A"\nfolder = "a"\nuses = []\nthird_party = []\n\n' \
        '[parts.b]\nname = "B"\nfolder = "b"\nuses = ["a"]\nthird_party = []\n'
TOOL = '\n[kinds.tool]\noutput = "t_{name}{exe}"\n' \
       'each = { run = ["{zig}", "cc", "-c", "{source}", "-o", "{object}"] }\n' \
       'steps = [{ run = ["{zig}", "cc", "{objects}", "-o", "{output}"] }]\n'
CUTS = {
    'whole': ('test.py', '    written = write(dict(scope, dumped=needed_only(scope, values, uses)) if uses else '
                         'scope, values)\n', '    written = write(scope, values)\n'),
    'parts': ('rewrite.py', "    for artifact in build.artifacts(config):\n", "    for artifact in build.artifacts(config.get('dumped', config)):\n"),
    'first': ('test.py', 'narrowed(case, texts) for case in cases', 'narrowed(case, texts[:1]) for case in cases'),
    'stored': ('test.py', "shared.arguments(('-k', str, 'append'),", "shared.arguments('-k',"),
    'wide': ('test.py', '        groups = [(group, cases) for group, cases in groups if group in args.group]\n',
             '        groups = groups if args.k else [(group, cases) for group, cases in groups '
             'if group in args.group]\n'),
    'quiet': ('test.py', "            die('no case has %s in its name' % text)\n", '            pass\n'),
    'made': ('test.py', '    made = build.made(needed_only(config, values, uses) if uses else config, values, ',
             '    made = build.made(config, values, '),
    'every': ('test.py', '    needed = config if args.built else needed_only(config, values, cases_of(config, values, '
                         'args), True)\n', '    needed = config\n'),
    'unshipped': ('test.py', 'needed_only(config, values, cases_of(config, values, args), True)',
                  'needed_only(config, values, cases_of(config, values, args))'),
    'stem': ('test.py', "        for name in dict.fromkeys([stem(output.name), mine['name']]):\n",
             "        for name in [stem(output.name)]:\n"),
    'archive': ('test.py', ".endswith(('{exe}', '.a'))", ".endswith('{exe}')"),
    'told': ('test.py', 'else (untold(case),))', 'else (case,))'),
    'twin': ('test.py', '    todo = [artifact for artifact, droppable in order if not droppable]\n',
             '    todo = [one for artifact, droppable in order if not droppable\n'
             '            for one in named[stem(build.output_of(config, values, artifact)[1].name)]]\n'),
}
# The rule that each cut must break. A run of a cut runs that rule only, and stops at the first seed that proves it.
RULE_OF = {'whole': 'dump', 'parts': 'dump', 'first': 'pick', 'stored': 'pick', 'wide': 'pick', 'quiet': 'pick',
           'archive': 'build', 'told': 'build', 'made': 'build', 'every': 'build', 'unshipped': 'build', 'stem': 'build', 'twin': 'build'}
WORDS = ('red', 'blue', 'green', 'tall', 'wide', 'flat')


def loaded(tools, mode):
    for name, module in list(sys.modules.items()):
        if Path(getattr(module, '__file__', None) or '-').parent == tools:
            del sys.modules[name]
    if mode in CUTS:
        name, old, new = CUTS[mode]
        text = (tools / name).read_text(encoding='utf-8')
        if old not in text:
            print('the cut text is not in %s: %s' % (name, old.strip()), flush=True)
        else:
            module = types.ModuleType(name[:-3])
            module.__file__ = str(tools / name)
            sys.modules[name[:-3]] = module
            exec(compile(text.replace(old, new), str(tools / name), 'exec'), module.__dict__)
    return importlib.import_module('test')


def drawn_project(draw, home):
    pool = ['src/s%d.c' % at for at in range(draw.randint(3, 7))]
    programs = []
    for at in range(draw.randint(2, 5)):
        programs.append(('p%d' % at, draw.choice('ab'), sorted(draw.sample(pool, draw.randint(1, min(3, len(pool))))),
                         'program'))
    picked = sorted(draw.sample([one[0] for one in programs], draw.randint(1, len(programs)))) + ['pt']
    lead = next(one for one in programs if one[0] == picked[0])
    programs.append(('pd', draw.choice('ab'), ['src/d.c'], 'program'))
    programs.append(('ps', 'b' if lead[1] == 'a' else 'a', [lead[2][0]], 'program'))
    programs.append(('pt', draw.choice('ab'), [draw.choice(pool)], 'tool'))
    archives = [('lib', 'a', ['src/f.c'], 'archive'), ('dyn', 'a', [draw.choice(pool)], 'library'), ('pd', draw.choice('ab'), ['src/e.c'], 'file')]
    text = '[project]\nname = "picks"\ntargets = %s\n\n%s%s' % (TARGETS, PARTS, TOOL)
    linker = draw.choice(programs)[0]
    for name, part, sources, kind in archives + programs:
        text += '\n[[artifact]]\nname = "%s"\nkind = "%s"\npart = "%s"\nsources = [%s]\n%s' % (
            name, kind, part, ', '.join('"%s"' % one for one in sources),
            'test = true\n' if (name, kind) == ('pd', 'program') else '')
        text += 'link = ["{out}/lib.a"]\n' if name == linker and kind != 'file' else ''
    (home / '.toolchain').mkdir(parents=True)
    (home / 'src').mkdir()
    (home / 'tests' / 'cases').mkdir(parents=True)
    (home / '.toolchain' / 'project.toml').write_text(text, encoding='utf-8')
    for source in pool + ['src/d.c', 'src/e.c', 'src/f.c']:
        (home / source).write_text('int f_%s(void) { return 1; }\n' % Path(source).stem, encoding='utf-8')
    return programs + archives, picked, linker in picked


def needed(artifacts, picked, linked):
    return [one for one in artifacts if one[0] in picked or one[3] in ('library', 'file') or linked and one[3] == 'archive']


def failing_uses(test, prepared, picked, broken):
    # The programs that failing_of names for a case whose true run and false variant each run 1 program.
    given = []
    case = {'name': 'a', 'run': [picked[0]], 'fail': {'open': 1}, 'false': {'run': ['pd']}}
    saved, test.changed = test.changed, lambda args, run, write, prepared, uses: given.extend(uses) or (0, 0, 0, 0, 0)
    try:
        test.failing_of(types.SimpleNamespace(part=None, broken=broken), *prepared, [('g', [case])])
    finally:
        test.changed = saved
    return {name for name in (picked[0], 'pd') if name in test.strings(given)}


def dumped_of(test, home, picked):
    saved = sys.argv
    sys.argv = ['test.py', '--root', str(home)]
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            config, values = test.build.ready(test.shared.arguments(), True)
            test.build.made = lambda config, values, tree=None, tests=True: []
            test.rewrite.settled = lambda values, run: None
            args = types.SimpleNamespace(part=None, group=None, k=None)
            jobs = test.changed(args, 'fail', lambda config, values: test.rewrite.dump_jobs(config, values),
                                (config, values), uses=cases_of(picked))[2]
    finally:
        sys.argv = saved
    found = {}
    for (source, _), (_, parts) in jobs.items():
        found.setdefault(source, set()).update(parts)
    return found


def cases_of(picked):
    return [{'name': name, 'run': [name if name == 'pt' else '{out}/%s{exe}' % name]} for name in picked]


def built_of(test, home, picked):
    saved, given = sys.argv, {}
    sys.argv = ['test.py', '--root', str(home)]

    def made(config, values, tree=None, tests=True):
        given.setdefault('runs', []).append(sorted((artifact['name'], artifact['kind'])
                                                   for artifact in config['artifact']))
        return [(artifact['name'], ['x']) for artifact in config['artifact']]
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            test.build.made, test.cases_of = made, lambda config, values, args: cases_of(picked)
            test.rewrite.settled = lambda values, run: None
            prepared = test.build.ready(test.shared.arguments(), True)
            given['uses'] = [failing_uses(test, prepared, picked, broken) for broken in (False, True)]
            test.changed(types.SimpleNamespace(part=None, group=None, k=None), 'fail', lambda config, values: {},
                         prepared, uses=cases_of(picked))
            test.built_of(test.options())
    finally:
        sys.argv = saved
    return given['runs'] + given['uses']


def build_checked(test, home, seed, reach):
    artifacts, picked, linked = drawn_project(random.Random(seed), home)
    fail = sorted((name, kind) for name, _, _, kind in needed(artifacts, picked, linked))
    shipped = sorted(set(fail) | {(name, kind) for name, _, _, kind in artifacts if (name, kind) != ('pd', 'program')})
    reach['dropped'] += len(artifacts) - len(fail)
    reach['shipped'] += len(shipped) - len(fail)
    reach['named'] += 'pt' in picked
    reach['linked'] += linked
    reach['twin'] += ('pd', 'file') in fail and 'pd' not in picked
    found, rule = built_of(test, home, picked), [fail, shipped, {picked[0]}, {picked[0], 'pd'}]
    if found == rule:
        return False
    print('seed %d: the picks %s build %s, and the rule gives %s' % (seed, ' '.join(picked), found, rule), flush=True)
    return True


def dump_checked(test, home, seed, reach):
    artifacts, picked, linked = drawn_project(random.Random(seed), home)
    kept = [one for one in needed(artifacts, picked, linked) if one[3] != 'file']
    sources = {source for _, _, mine, _ in kept for source in mine}
    parts = {source: {part for _, part, mine, _ in artifacts if source in mine} for source in sources}
    reach['dropped'] += len({source for _, _, mine, _ in artifacts for source in mine} - sources)
    reach['parts'] += sum(parts[source] != {part for _, part, mine, _ in kept if source in mine}
                          for source in sources)
    found = dumped_of(test, home, picked)
    if found == parts:
        return False
    print('seed %d: the picks %s dump %s, and the rule gives %s' % (
        seed, ' '.join(picked), sorted((one, sorted(found[one])) for one in found),
        sorted((one, sorted(parts[one])) for one in parts)), flush=True)
    return True


def drawn_groups(draw):
    groups, count = [], 0
    for at in range(draw.randint(2, 4)):
        cases = []
        for _ in range(draw.randint(1, 4)):
            name = '%s %s c%d' % (draw.choice(WORDS), draw.choice(WORDS), count)
            count += 1
            if draw.random() < 0.5:
                cases.append({'name': name})
            else:
                cases.append({'name': name, 'rows': [{'name': '%s r%d' % (draw.choice(WORDS), one)}
                                                     for one in range(draw.randint(1, 3))]})
        groups.append(('g%d' % at, cases))
    return groups


def names_of(groups):
    return [name for _, cases in groups for case in cases
            for name in [case['name']] + [row['name'] for row in case.get('rows', [])]]


def drawn_options(draw, groups):
    how = draw.choice(('k', 'group', 'both'))
    named = draw.sample([group for group, _ in groups], draw.randint(1, 2)) if how != 'k' else []
    names = names_of([one for one in groups if one[0] in named or not named])
    texts = [draw.choice(draw.choice(names).split()) for _ in range(draw.randint(1, 3))] if how != 'group' else []
    return named, texts


def forced_options(groups):
    return [groups[0][0], groups[1][0]], [groups[0][1][0]['name'].split()[-1], groups[1][1][-1]['name'].split()[0]]


def oracle(groups, named, texts):
    groups = [one for one in groups if one[0] in named or not named]
    lost = [text for text in texts if not any(text in name for name in names_of(groups))]
    if lost:
        return 'an error: test.py: no case has %s in its name' % lost[0]
    found = []
    for group, cases in groups:
        if not texts:
            found.append((group, cases))
        else:
            kept = []
            for case in cases:
                rows = [row for row in case.get('rows', []) if any(text in row['name'] for text in texts)]
                if any(text in case['name'] for text in texts):
                    kept.append(case)
                elif rows:
                    kept.append(dict(case, rows=rows))
            found.append((group, kept))
    return [(group, cases) for group, cases in found if cases]


def flat(groups):
    if isinstance(groups, str):
        return groups
    return [(group, case['name'], row['name']) for group, cases in groups for case in cases
            for row in case.get('rows', [{'name': ''}])]


def reached(groups, named, texts, reach):
    if 'none' in texts:
        reach['lost'] += 1
        return
    first = flat(oracle(groups, named, texts[:1]))
    for one in flat(oracle(groups, named, texts)):
        reach['later'] += one not in first
    outside = names_of([one for one in groups if named and one[0] not in named])
    reach['outside'] += sum(any(text in name for text in texts) for name in outside)


def picked_of(test, named, texts, groups):
    saved = sys.argv
    sys.argv = ['test.py'] + [one for group in named for one in ('--group', group)] + \
        [one for text in texts for one in ('-k', text)]
    try:
        return test.chosen_groups({}, groups, test.options())
    except (Exception, SystemExit) as error:
        return 'an error: %s' % error
    finally:
        sys.argv = saved


def pick_checked(test, seed, reach):
    draw, wrong = random.Random(seed), 0
    groups = drawn_groups(draw)
    forced = forced_options(groups)
    for named, texts in [drawn_options(draw, groups) for _ in range(8)] + [forced, (forced[0], forced[1] + ['none'])]:
        reached(groups, named, texts, reach)
        found, rule = picked_of(test, named, texts, groups), oracle(groups, named, texts)
        if found != rule:
            wrong += 1
            print('seed %d: --group %s -k %s picks %s, and the rule gives %s' % (
                seed, named, texts, flat(found), flat(rule)), flush=True)
    return wrong


def digest_of(seed, home):
    # The drawn values of 1 seed, with no name of the seed or of its folder.
    draw = random.Random(seed)
    groups = drawn_groups(draw)
    made = [drawn_project(random.Random(seed), home), groups, [drawn_options(draw, groups) for _ in range(8)]]
    return hashlib.sha256(repr(made).encode()).hexdigest()[:16]


def rules_of(test, mode, seeds, work):
    # Each rule of the mode with its count of failed seeds, the count of the seeds that it ran, and its reach.
    picks = {'picks that only a later -k makes': 'later', 'names outside the named groups that a -k holds': 'outside',
             '-k that no name holds': 'lost'}
    dumps = {'dropped sources': 'dropped', 'parts from programs that no case runs': 'parts'}
    builds = {'artifacts that changed drops': 'dropped', 'shipped programs that only built_of keeps': 'shipped',
              'cases that name the artifact': 'named', 'picked programs that link the archive': 'linked', 'files with the name of a dropped program': 'twin'}
    checks = (('pick', picks, lambda seed, reach: bool(pick_checked(test, seed, reach))),
              ('dump', dumps, lambda seed, reach: dump_checked(test, work / 'dump' / str(seed), seed, reach)),
              ('build', builds, lambda seed, reach: build_checked(test, work / 'build' / str(seed), seed, reach)))
    for name, texts, check in checks:
        if RULE_OF.get(mode, name) != name:
            continue
        reach = dict.fromkeys(texts.values(), 0)
        failed, ran = 0, 0
        while ran < len(seeds) and (mode == 'kept' or not failed or not all(reach.values())):
            failed += check(seeds[ran], reach)
            ran += 1
        yield name, failed, ran, {text: reach[key] for text, key in texts.items()}


def main():
    root, seeds, work = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
    seeds = [int(one) for one in seeds.read_text(encoding='utf-8').split()]
    tools = root / '.toolchain' / 'tools'
    sys.path.insert(0, str(tools))
    for number, line in enumerate(sys.stdin):
        mode, fails = line.strip(), 0
        print('row %d:' % (number + 1), flush=True)
        for name, failed, ran, reach in rules_of(loaded(tools, mode), mode, seeds, work / str(number)):
            print('the %s rule: %d seeds, %d fail' % (name, ran, failed))
            for text, count in reach.items():
                print('the reach of %s: %d' % (text, count))
            missed = sum(not count for count in reach.values())
            # The line of the claim does not name the mode. In kept, a kind that no seed reached counts as a fail.
            # A cut that misses a kind counts 0, so --break tells it.
            fails += failed + missed if mode == 'kept' else 0 if missed else failed
        print('inputs: ' + ' '.join(digest_of(seed, work / str(number) / 'drawn' / str(seed)) for seed in seeds))
        print('the rules of the picks: %d seeds, %d fail' % (len(seeds), fails))
        print('row %d done' % (number + 1))
        print('', flush=True)


if __name__ == '__main__':
    main()

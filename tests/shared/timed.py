# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import collections
import hashlib
import random
from pathlib import Path

# The 3 rules of tools/reference.py: docs/tools/reference.py.md.
# compared: each seed draws rows of words, numbers and units, and the files of runs that hold them, for 1 or 2 pairs.
# The model knows of each number whether it is a time, since it wrote the row. It gives the whole report: each slower
# time, each row that only 1 tree has, and the 2 counts, in the order of the first file.
# prepared: each seed draws the files that the folder of the controls holds, those that a server gives, the flags of the
# build, and a target. The model gives the files that stay, the lines, and the commands of zig.
# paired: each seed draws 2 commits, which of them have a worktree, the numbers of the 12 runs, and a step that fails.
# The model gives each step in its order, the files of the runs, and the report. It runs no git, no build and no program.
UNITS = ('ns', 'us', 'ms')
CONTROLS = ('flecs_ref', 'entt_ref', 'floor')
COMMANDS = ('storage measure', 'storage weigh', *CONTROLS[1:])
COMPARED = {
    'units': (("('ns', 'us', 'ms')", "('ns', 'us')"),),
    'carry': (('(following in UNITS or unit)', 'following in UNITS'),),
    'early': (('(following in UNITS or unit) and not inside', 'not inside'),),
    'inside': ((' and not inside', ''),),
    'middle': (("row.rfind('(', 0, begin) > row.rfind(')', 0, begin)", "word[0] == '('"),),
    'comma': (("words[i + 1].rstrip(',;')", 'words[i + 1]'),),
    'twins': (('counts[text] = count + 1', 'counts[text] = 0'),),
    'digits': (("word.replace(core, '#', 1)", "word.replace(core, '#' * len(core), 1)"),),
    'again': (('command, counts = row[4:].strip(), {}', 'command = row[4:].strip()'),),
    'least': (('> spread:', '>= spread:'),),
    'either': (('for old, new in pairs]', 'for old, new in pairs[:1]]'),),
    'control': (("'control' if command in CONTROLS else 'slower'", "'slower'"),),
    'lone': (('sorted(rows, key=rows.get)', '()'),),
    'head': (('elif found and command and', 'elif found and'),),
    'order': (('sorted(slower, key=ORDER.get)', 'sorted(slower)'),),
    'there': (('is not there', 'is lost'),),
    'empty': (('if not found:', 'if False:'),),
}
PREPARED = {
    'digest': (('if found != digest:', 'if False:'),),
    'part': (('        part.unlink()\n', ''),),
    'failed': (('except OSError', 'except EOFError'),),
    'held': (('== digest:\n                continue', '== digest:\n                pass'),),
    'stale': (('            path.unlink(missing_ok=True)\n', ''),),
    'flags': (("[zig, 'cc', '-std=c23', *flags, source / 'floor.c'", "[zig, 'cc', '-std=c23', source / 'floor.c'"),),
    'object': (("'flecs-%s.o' % shared.sha256(' '.join(str(c) for c in compiled).encode())[:16]", "'flecs.o'"),),
    'tree': (('built(prepared(ROOT, args.target)[0], out)', 'built(values, out)'),),
    'target': (('values, ours = prepared(args.root, args.target)', 'values, ours = prepared(args.root, None)'),),
    'here': (('tree_of(root, target), here=True)', 'tree_of(root, target), here=False)'),),
}
RUN_OLD = "        texts['old2'].append(measured(number, ours['old'], out, values['exe']))\n"
RUN_NEW = RUN_OLD.replace('old', 'new')
PAIRED = {
    'prune': (("    run(['git', '-C', ROOT, 'worktree', 'prune'])\n", ''),),
    'worktree': (("if (tree / '.git').is_file():", 'if tree.is_file():'),),
    'commit': (("'checkout', '--quiet', '--detach', commit]", "'checkout', '--quiet', '--detach', old]"),),
    'fetch': (("'--root', tree]", "'--root', ROOT]"),),
    'build': (('build.build(tree_of(tree, target)', 'build.build(tree_of(ROOT, target)'),),
    'side': (('ours[side] = prepared(tree, target)', 'ours[side] = prepared(ROOT, target)'),),
    'controls': (('built(prepared(ROOT, target)[0], out)', 'built(values, out)'),),
    'first': (("        measured(0, ours[side], out, values['exe'])\n", '        pass\n'),),
    'turn': ((RUN_NEW + RUN_OLD, RUN_OLD + RUN_NEW),),
    'pair': (("(folder / 'old2.txt', folder / 'new2.txt')", "(folder / 'new2.txt', folder / 'old2.txt')"),),
    'report': (("write_text('\\n'.join(lines) + '\\n', encoding", "write_text('', encoding"),),
}
MACHINE = []


# A row is a list of words: a text, or a number with what stands around it, and whether it is a time.
def drawn_row(draw):
    row, unit = [draw.choice('abcxyz')], False
    for _ in range(draw.randint(1, 4)):
        kind = draw.choice(('timed', 'timed', 'bare', 'size', 'group', 'word'))
        whole = draw.random() < 0.3
        if kind == 'timed':
            row += [('', '', whole, True), draw.choice(UNITS) + draw.choice(('', '', ',', ';'))]
            unit = True
        elif kind == 'bare':
            row += [('', draw.choice(('', ':', ',')), whole, unit), draw.choice(('first', 'then'))]
        elif kind == 'size':
            row += [('', '', whole, unit), 'KB']
        elif kind == 'group':
            row += [('(', '', True, False), 'of', ('', draw.choice((')', '):')), True, False)] if draw.random() < 0.6 \
                else [('(', ')', True, False)]
        else:
            row.append(draw.choice(('alone', 'first')))
    return row


def text_of(row):
    return ' '.join(one if isinstance(one, str) else one[0] + '#' + one[1] for one in row)


def written(draw, row, values):
    left = iter(values)
    words = [one if isinstance(one, str) else one[0] + next(left) + one[1] for one in row]
    return ''.join(word + ' ' * draw.choice((1, 1, 2, 3)) for word in words)


def drawn_files(draw):
    rows = [(command, drawn_row(draw)) for command in draw.sample(COMMANDS, draw.randint(1, 3))
            for _ in range(draw.randint(1, 3))]
    rows = [one for one in rows for _ in range(draw.choice((1, 1, 2)))]
    bases = [[draw.choice((3, 5, 95, 99, 640)) for _ in row] for _, row in rows]
    files, missing = [], draw.choice((None, None, draw.randrange(len(rows))))
    for _ in range(draw.choice((1, 1, 2))):
        moves = [[draw.choice((0, 0, 1, 2, 4)) for _ in row] for _, row in rows]
        for side in (0, 1):
            files.append([[None if (at == missing and draw.random() < 0.5) else [
                ('%d' % value if one[2] else '%d.%d' % divmod(value, 10)) for one, base, move in zip(
                    [one for one in row if not isinstance(one, str)], bases[at], moves[at])
                for value in [base + side * move + draw.choice((0, 0, 1, 2))]]
                for at, (_, row) in enumerate(rows)] for _ in range(draw.randint(1, 3))])
    return rows, files, draw.choice(('', '', '', '', '', 'there', 'empty')), draw.randrange(1 << 30)


# The lines of 1 run. The first row stands before each command, so it is no row of the run.
def lines_of(draw, rows, run, number, at):
    lines, command = ['==== run %d' % (number + 1), written(draw, ['x', ('', '', True, True), 'ns'], [str(number + at)])], None
    for (mine, row), values in zip(rows, run):
        if mine != command:
            command = mine
            lines.append('==== ' + command)
        if values is not None:
            lines.append(written(draw, row, values))
    return lines


def put_files(folder, given):
    rows, files, wrong, seed = given
    draw, paths = random.Random(seed), []
    for at, runs in enumerate(files):
        path = folder / ('%d.txt' % at)
        paths.append(path)
        lines = [line for number, run in enumerate(runs) for line in lines_of(draw, rows, run, number, at)]
        if wrong == 'empty' and at == len(files) - 1:
            lines = [line for line in lines if not line.startswith('==== run')]
        path.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    if wrong == 'there':
        paths[-1].unlink()
    return paths


# The times of 1 run: the key is the command, the text, the place and the count of the row.
def times_of(rows, run):
    found, counts = {}, {}
    for (command, row), values in zip(rows, run):
        if values is None:
            continue
        text = text_of(row)
        count = counts.get((command, text), 0)
        counts[command, text] = count + 1
        for place, (one, value) in enumerate(zip([one for one in row if not isinstance(one, str)], values)):
            if one[3]:
                found[command, text, place + 1, count] = value
    return found


def tenths(value):
    return int(value.replace('.', '')) * (1 if '.' in value else 10)


def report_of(given, reach):
    rows, files, _, _ = given
    runs = [[times_of(rows, run) for run in one] for one in files]
    order = list(dict.fromkeys(key for one in runs for run in one for key in run))
    both = [key for key in order if all(key in run for one in runs for run in one)]
    # A row that no run of a pair has is in no tree of that pair.
    pairs = [old + new for old, new in zip(runs[::2], runs[1::2])]
    lone = dict.fromkeys((c, t, n) for c, t, p, n in order for pair in pairs
                         if 0 < sum((c, t, p, n) in run for run in pair) < len(pair))
    lines, slower = [], []
    for key in both:
        told, late = [], []
        for old, new in zip(runs[::2], runs[1::2]):
            sides = [sorted((run[key] for run in side), key=tenths) for side in (old, new)]
            (a, b), (c, d) = ((side[0], side[-1]) for side in sides)
            spread = max(tenths(b) - tenths(a), tenths(d) - tenths(c))
            late.append(tenths(c) - tenths(a) > spread)
            reach['by the spread'] += tenths(c) - tenths(a) == spread and spread > 0
            told.append('%s: %s: %s, row %d, number %d: %s to %s, then %s to %s' % (
                'control' if key[0] in CONTROLS else 'slower', key[0], key[1], key[3] + 1, key[2], a, b, c, d))
        reach['1 pair of 2'] += len(set(late)) == 2
        if all(late):
            slower.append(key)
            lines += told
    lines += ['only in one tree: %s: %s, row %d' % (c, t, n + 1) for c, t, n in lone]
    reach['slower'] += bool(slower)
    reach['a lone row'] += bool(lone)
    for name, mine in (('Bridge', False), ('the control rows', True)):
        counts = [sum((key[0] in CONTROLS) == mine for key in keys) for keys in (slower, both)]
        lines.append('%d of %d times of %s are slower' % (*counts, name))
    return lines


def compared(reference, tell, folder, given, reach):
    paths = put_files(folder, given)
    argv = []
    for old, new in zip(paths[::2], paths[1::2]):
        argv += ['--compare', old.as_posix(), new.as_posix()]
    reference.ORDER.clear()
    got = tell(reference.main, argv)
    want = {'there': ['status 1: reference.py: %s is not there' % paths[-1].as_posix()],
            'empty': ['status 1: reference.py: %s holds no run' % paths[-1].as_posix()]}.get(given[2])
    want = want or report_of(given, reach)
    reach['a wrong file'] += bool(given[2])
    odd = next((at for at in range(max(len(got), len(want))) if got[at:at + 1] != want[at:at + 1]), None)
    return [] if odd is None else ['line %d is %s, and the model has %s' % (odd, got[odd:odd + 1], want[odd:odd + 1])]


def drawn_tree(draw):
    files = [(name, draw.choice(('none', 'good', 'bad')), draw.choice(('good', 'good', 'bad', 'none')),
              draw.randrange(1000)) for name in draw.sample('abcdef', draw.randint(1, 3))]
    builds = [(draw.choice(('zig', 'zig2')), draw.sample(('-fa=1', '-fb=2', '-fc=3'), draw.randint(0, 3)),
               draw.choice(('windows', 'linux'))) for _ in range(draw.randint(1, 4))]
    return files, builds, draw.choice(('none', 'mine', 'stranger', 'elsewhere')), draw.random() < 0.5


def fetched(reference, tell, folder, files, reach):
    want, lines, served = {}, [], folder / 'served'
    served.mkdir()
    pinned = {}
    for name, held, given, number in files:
        good = '%s %d' % (name, number)
        pinned[name + '.c'] = hashlib.sha256(good.encode()).hexdigest()
        for where, state in ((folder / 'out' / 'x', held), (served, given)):
            if state != 'none':
                where.mkdir(parents=True, exist_ok=True)
                (where / (name + '.c')).write_text(good if state == 'good' else 'not ' + good, encoding='utf-8')
    stopped = False
    for name, held, given, number in files:
        good = '%s %d' % (name, number)
        if stopped or held == 'good':
            want.update({name + '.c': {'good': good, 'bad': 'not ' + good}[held]} if held != 'none' else {})
            continue
        url = served.as_uri() + '/' + name + '.c'
        lines.append('fetching ' + url)
        if given == 'good':
            want[name + '.c'] = good
            continue
        stopped = True
        digest = hashlib.sha256(('not ' + good).encode()).hexdigest()
        lines.append('status 1: reference.py: ' + (
            '%s did not download: ' % url if given == 'none' else
            '%s.c is not the pinned file: its sha256 is %s' % (name, digest)))
        reach['no download' if given == 'none' else 'a wrong download'] += 1
    reach['a stale file'] += any(held == 'bad' for _, held, _, _ in files)
    reference.PINNED = {'x': (served.as_uri() + '/', pinned)}
    got = tell(lambda: reference.fetched(folder / 'out'), [])
    have = {path.name: path.read_text(encoding='utf-8') for path in (folder / 'out' / 'x').glob('*')}
    faults = [] if have == want else ['the folder holds %s, and the model %s' % (have, want)]
    same = len(got) == len(lines) and all(a.startswith(b) for a, b in zip(got, lines))
    return faults + ([] if same else ['it says %s, and the model %s' % (got, lines)])


def built(reference, folder, builds, reach):
    commands = []

    def run(command, **more):
        commands.append([str(part) for part in command])
        made = Path(commands[-1][commands[-1].index('-o') + 1])
        made.parent.mkdir(parents=True, exist_ok=True)
        made.write_text('made', encoding='utf-8')
        return ''
    reference.run = run
    seen, faults = set(), []
    for zig, flags, system in builds:
        commands.clear()
        values = {'zig': zig, 'exe': '.exe', 'target': 'the-target', 'system': system, 'aligned': flags}
        reference.built(values, folder / 'made')
        fresh = (zig, *flags) not in seen
        seen.add((zig, *flags))
        reach['a build again'] += not fresh
        made = [Path(one[one.index('-o') + 1]).stem.split('-')[0] for one in commands]
        want = ['flecs'] * fresh + ['flecs_ref', 'entt_ref', 'floor']
        bare = [name for name, one in zip(made, commands)
                if one[0] != zig or not {'-O2', '-DNDEBUG', 'the-target', *flags} <= set(one)
                or not all(Path(part).is_file() for part in one if part.startswith(str(reference.ROOT / 'tests')))
                or not any(part.endswith(('.c', '.cpp')) for part in one)]
        if made != want or bare:
            faults.append('a build with %s of %s makes %s, and %s with no flag' % (zig, flags, made, bare))
        if ('-lws2_32' in commands[-3]) != (system == 'windows'):
            faults.append('a build for %s links %s' % (system, commands[-3]))
    return faults


def aimed(reference, tell, folder, aim, other, machine):
    target, exe = machine
    names = ['x86_64-windows-gnu', 'x86_64-linux-gnu', 'aarch64-macos', 'aarch64-linux-gnu', 'aarch64-windows-gnu']
    (folder / '.toolchain').mkdir()
    (folder / '.toolchain' / 'project.toml').write_text(
        '[project]\nname = "timed"\ntargets = %s\n\n[targets.nowhere]\nruns_on = []\n'
        % str(names + ['nowhere']).replace("'", '"'),
        encoding='utf-8')
    argv = {'none': [], 'mine': ['--target', target], 'stranger': ['--target', 'nobody'],
            'elsewhere': ['--target', 'nowhere']}[aim]
    got = tell(reference.main, ['--root', str(folder), *argv])
    want = 'status 1: reference.py: ' + {
        'stranger': 'no target nobody; the targets: ',
        'elsewhere': 'nowhere does not run here: build it, and test it where it runs'}.get(
            aim, '%s/build/%s/scratch/storage%s is not built: run python project.py test'
            % (folder.as_posix(), target, exe))
    faults = [] if len(got) == 1 and got[0].startswith(want) else ['the target %s: it says %s' % (aim, got)]
    trees = []
    reference.prepared = lambda root, target: ({'exe': '', 'tree': Path(root).resolve()}, Path(root))
    reference.fetched = lambda out: None
    reference.built = lambda values, out: trees.append(values['tree'])
    reference.measured = lambda number, ours, out, exe: trees.append(ours) or ''
    tell(reference.main, ['--times', '1', *(['--root', str(folder)] if other else [])])
    want = [reference.ROOT, folder if other else reference.ROOT]
    return faults + ([] if trees == want else ['the controls and storage come from %s' % trees])


def prepared(reference, tell, folder, given, reach):
    files, builds, aim, other = given
    reach['the target ' + aim] += 1
    kept = reference.built, reference.fetched, reference.prepared, reference.run
    faults = fetched(reference, tell, folder, files, reach) + built(reference, folder, builds, reach) \
        + aimed(reference, tell, folder, aim, other, MACHINE)
    reference.built, reference.fetched, reference.prepared, reference.run = kept
    return faults


def drawn_pair(draw):
    rows = [(command, drawn_row(draw)) for command in draw.sample(COMMANDS, 2)]
    bases = [[draw.choice((3, 95, 640)) for _ in row] for _, row in rows]
    moves = [[draw.choice((0, 2, 4, 9)) for _ in row] for _, row in rows]
    # The files of the runs are old1, new1, old2 and new2, with 3 runs each.
    files = [[[['%d' % value if one[2] else '%d.%d' % divmod(value, 10) for one, base, move in zip(
        [one for one in row if not isinstance(one, str)], bases[at], moves[at])
        for value in [base + side * move + draw.choice((0, 0, 1, 3))]] for at, (_, row) in enumerate(rows)]
        for _ in range(3)] for side in (0, 1, 0, 1)]
    commits = ['%07x' % draw.randrange(1 << 28) for _ in 'ab']
    return rows, files, commits, [draw.random() < 0.5 for _ in 'ab'], draw.choice(('none',) * 4 + ('git', 'fetch', 'build')), \
        draw.choice(('here', None)), draw.randrange(1 << 30)


def steps_of(root, given):
    _, _, commits, held, _, target, _ = given
    steps = [('git', '-C', root, 'worktree', 'prune')]
    trees = [root / 'build' / 'timing' / side for side in ('old', 'new')]
    for tree, commit, has in zip(trees, commits, held):
        steps += [('git', '-C', tree, 'checkout', '--quiet', '--detach', commit) if has else
                  ('git', '-C', root, 'worktree', 'add', '--quiet', '--detach', tree, commit),
                  ('fetch', root / '.toolchain' / 'tools' / 'fetch.py', '--root', tree), ('build', tree, target)]
    turns = [0, 1] * 4 + [1, 0] * 3
    return steps + [('pinned files',), ('controls', root)] + [('run', trees[turn]) for turn in turns]


# Each step of the tool that starts a program is a function here, which notes it. A step that fails ends the tool.
def paired(reference, tell, folder, given, reach):
    rows, files, commits, held, stop, target, seed = given
    draw, steps, want = random.Random(seed), [], steps_of(folder, given)
    texts = [['\n'.join(lines_of(draw, rows, run, number, at)) + '\n' for number, run in enumerate(runs)]
             for at, runs in enumerate(files)]
    left = {'old': ['==== run 0\n', *texts[0], *texts[2]], 'new': ['==== run 0\n', *texts[1], *texts[3]]}
    for side, has in zip(('old', 'new'), held):
        if has:
            (folder / 'build' / 'timing' / side).mkdir(parents=True)
            (folder / 'build' / 'timing' / side / '.git').write_text('a worktree', encoding='utf-8')

    def noted(*step):
        steps.append(step)
        if step[0] == stop:
            raise SystemExit('stopped at ' + stop)

    def measured(number, ours, out, exe):
        noted('run', ours)
        return left[ours.name].pop(0)
    kept = {name: getattr(reference, name) for name in ('ROOT', 'run', 'prepared', 'fetched', 'built', 'measured', 'ORDER')}
    build = reference.build.build
    reference.ROOT, reference.ORDER, reference.measured = folder, {}, measured
    reference.run = lambda command: noted('git' if command[0] == 'git' else 'fetch', *command[1:])
    reference.prepared = lambda root, target: ({'exe': '', 'tree': root}, root)
    reference.fetched = lambda out: noted('pinned files')
    reference.built = lambda values, out: noted('controls', values['tree'])
    reference.build.build = lambda args, here: noted('build', args.root, args.target)
    got = tell(reference.main, ['--pair', *commits, *(['--target', target] if target else [])])
    for name, value in kept.items():
        setattr(reference, name, value)
    reference.build.build = build
    runs = folder / 'build' / 'timing' / 'runs' / '-'.join(commits)
    have = {path.name: path.read_text(encoding='utf-8') for path in runs.glob('*')}
    lines, made = ['status 1: stopped at ' + stop], {}
    if stop == 'none':
        seen = collections.Counter()
        lines = report_of((rows, files, '', 0), seen)
        for kind in ('slower', '1 pair of 2'):
            reach[kind] += seen[kind]
        made = {'report.txt': '\n'.join(lines) + '\n'}
        made.update({name + '.txt': ''.join(text) for name, text in zip(('old1', 'new1', 'old2', 'new2'), texts)})
    else:
        want = want[:[step[0] for step in want].index(stop) + 1]
        reach['a step that fails'] += 1
    reach['a new worktree'] += not all(held)
    reach['a kept worktree'] += any(held)
    faults = [] if steps == want else ['the steps are %s, and the model has %s' % (steps, want)]
    faults += [] if got == lines else ['it says %s, and the model has %s' % (got, lines)]
    return faults + ([] if have == made else ['the files are %s, and the model has %s' % (have, made)])


RULES = {
    'compared': ('tools/reference.py', drawn_files, compared, 60, (
        'by the spread', '1 pair of 2', 'slower', 'a lone row', 'a wrong file'), COMPARED),
    'prepared': ('tools/reference.py', drawn_tree, prepared, 16, (
        'no download', 'a wrong download', 'a stale file', 'a build again', 'the target none', 'the target mine',
        'the target stranger', 'the target elsewhere'), PREPARED),
    'paired': ('tools/reference.py', drawn_pair, paired, 24, (
        '1 pair of 2', 'slower', 'a step that fails', 'a new worktree', 'a kept worktree'), PAIRED)}

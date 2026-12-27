# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import contextlib
import hashlib
import importlib
import io
import random
import shutil
import sys
from pathlib import Path

# eachless: a kind with no step each gives no dump job.
# results: dumps of rewrite.py keeps the result of a use beside each tree. Each seed draws a source, a header, a -D that
# the source reads, a target, a version of zig, the names of the use, and a result of nested tuples, sets, lists and
# dictionaries. Then it changes 1 part at a time. The rule: the use runs again for each changed part, and gives the
# result of that change. With no change it does not run, and dumps gives the same values of the same types. A change of
# the names needs no new tree, and each other change dumps the tree again. In each second seed the source names no name
# of the use: then no change dumps a tree, and the use gets an empty one. The dump is a stub, so nothing compiles. Each other word after results cuts 1 part out of the key, and forms makes each tuple
# of a kept result a list.
PROJECT = ('[project]\nname = "eachless"\ntargets = ["x86_64-linux-gnu", "aarch64-linux-gnu", "aarch64-macos", '
           '"x86_64-windows-gnu", "aarch64-windows-gnu"]\n')
ARTIFACT = '\n[[artifact]]\nname = "noted%d.txt"\nkind = "file"\nsources = ["src/%s"]\nflags = [%s]\n'
NOTES = ('a note', '-DNOTED=1', '-Isrc', '-o', '-fsyntax-only', 'src/f0.c')


def drawn(seed):
    draw = random.Random(seed)
    rows = [(number, 'f%d.%s' % (number, draw.choice(('c', 'txt'))), draw.sample(NOTES, draw.randrange(len(NOTES))))
            for number in range(draw.randint(1, 4))]
    return PROJECT + ''.join(ARTIFACT % (number, name, ', '.join('"%s"' % note for note in notes))
                             for number, name, notes in rows), [name for _, name, _ in rows]


def jobs_of(rewrite, project, text, sources, broken):
    (project / '.toolchain').mkdir(parents=True)
    (project / 'src').mkdir()
    (project / '.toolchain' / 'project.toml').write_text(text, encoding='utf-8')
    for name in sources:
        (project / 'src' / name).write_text('int one(void) { return 1; }\n', encoding='utf-8')
    tools = importlib.import_module('shared')
    build = rewrite.build
    planned = build.planned
    if broken:
        build.planned = lambda config, values, artifact: (lambda kind, mine: (dict(kind, each={}), mine))(
            *planned(config, values, artifact))
    saved = sys.argv
    sys.argv = ['test.py', '--root', str(project)]
    try:
        config, values = build.ready(tools.arguments(), True)
        return ['%s has a job' % source for source, _ in rewrite.dump_jobs(config, values)]
    except (Exception, SystemExit) as error:
        return ['it stops: %s' % error]
    finally:
        sys.argv, build.planned = saved, planned


def eachless(rewrite, home, seeds, broken):
    made = [(seed, *drawn(seed)) for seed in seeds]
    wrong = ['seed %d: %s' % (seed, fault) for seed, text, sources in made
             for fault in jobs_of(rewrite, home / str(seed), text, sources, broken)]
    print('inputs: ' + ' '.join(hashlib.sha256(text.encode()).hexdigest()[:16] for _, text, _ in made), flush=True)
    return '\n'.join(wrong + ['a kind with no step each gives no dump job: %s' % ('no' if wrong else 'yes')])


def drawn_value(draw, depth=0):
    kind = draw.choice(('tuple', 'list', 'set', 'dict')) if depth < 3 else 'text'
    count = draw.randint(1, 3)
    if kind == 'dict':
        return {('k', at): drawn_value(draw, depth + 1) for at in range(count)}
    if kind == 'set':
        return {(draw.randrange(99), 'at'), (draw.randrange(99), 'end')}
    if kind == 'text':
        return draw.choice((None, True, draw.randrange(1 << 40), 'a "text"'))
    return {'tuple': tuple, 'list': list}[kind](drawn_value(draw, depth + 1) for _ in range(count))


def cut_key(rewrite, cut):
    scan, digest, counted = rewrite.scan, rewrite.scan.digest, rewrite.key_counted
    if cut in ('source', 'header'):
        name = {'source': 'a.c', 'header': 'b.h'}[cut]
        scan.digest = lambda path, memo: b'' if path.name == name else digest(path, memo)
    if cut in ('flags', 'target'):
        left = {'flags': '-DREAD=', 'target': 'x86_64-'}[cut]
        rewrite.key_counted = lambda flag, *rest: not flag.startswith(left) and counted(flag, *rest)
    if cut == 'compiler':
        rewrite.keyed = lambda key, compiler: key
    if cut == 'names':
        rewrite.mark_of = lambda *about, mark=rewrite.mark_of: mark(about[0])
    if cut == 'nameless':
        rewrite.nameless = lambda *about: True
    if cut == 'trees':
        rewrite.kept_tree = lambda root, folder, key, command: rewrite.dumped(command, root)
    if cut == 'forms':
        rewrite.result_of = lambda *given, whole=rewrite.result_of: listed(whole(*given))


def listed(value):
    return [listed(one) for one in value] if isinstance(value, tuple) else value


def typed(value):
    # The value with the type of each part, since a tuple and a list, or True and 1, can compare as equal.
    if isinstance(value, dict):
        return 'dict', [(typed(key), typed(one)) for key, one in value.items()]
    if isinstance(value, (tuple, list, set)):
        return type(value).__name__, [typed(one) for one in (sorted(value) if isinstance(value, set) else value)]
    return type(value).__name__, value


def result_faults(rewrite, home, seed, cut):
    draw = random.Random(seed)
    for folder in ('src', 'zig/lib/include'):
        (home / folder).mkdir(parents=True)
    calls = seed % 2 == 0
    texts = {'a.c': '#include "b.h"\nint a%d = READ;\n%s' % (draw.randrange(99), 'int *at = &malloc;\n' * calls), 'b.h': 'int b%d;\n' % draw.randrange(99)}
    parts = {'flags': str(draw.randrange(99)), 'target': 'x86_64-linux-gnu', 'compiler': '0.%d' % draw.randrange(99),
             'names': ['malloc', 'free'][:draw.randint(1, 2)], 'tool': b'the tool'}
    root_value = ('the root', drawn_value(draw))
    runs, trees, faults = [], [], []

    def dumped():
        for name, text in texts.items():
            (home / 'src' / name).write_text(text, encoding='utf-8')
        rewrite.OWN = b'the tool' if cut == 'tool' else parts['tool']
        line = [str(home / 'zig' / 'zig'), 'cc', '-target', parts['target'], '-Isrc', '-DREAD=' + parts['flags'], '-o', 'a.dump', 'src/a.c']
        made = (root_value, tuple(sorted(texts.items())), repr(sorted(parts.items())))
        with contextlib.redirect_stdout(io.StringIO()):
            _, found = rewrite.dumps(home, [('src/a.c', line)], 1, home / 'trees',
                                     lambda top, path, tree: runs.append(1) or (tree, made), parts['compiler'],
                                     rewrite.mark_of('found', parts['names']), parts['names'])
        return (trees[-1] if calls and trees else {}, made), *found.values()
    rewrite.dumped = lambda command, root: trees.append({'inner': [draw.randrange(99), 'a "text"']}) or trees[-1]
    for part in ('nothing', 'source', 'header', 'flags', 'target', 'compiler', 'names', 'tool'):
        if part in ('source', 'header'):
            texts[{'source': 'a.c', 'header': 'b.h'}[part]] += 'int more;\n'
        elif part != 'nothing':
            parts[part] = {'flags': parts['flags'] + '1', 'target': 'x86_64-windows-gnu', 'compiler': '1.0',
                           'names': parts['names'] + ['calloc'], 'tool': b'another tool'}[part]
        for again in (False, True):
            before, had = len(runs), len(trees)
            made, found = dumped()
            if typed(found) != typed(made):
                faults.append('seed %d: %s changed, and dumps gives another result' % (seed, part))
            if (len(runs) - before) != (not again):
                faults.append('seed %d: %s changed, and the use ran %d times' % (seed, part, len(runs) - before))
            if (len(trees) - had) != (calls and not again and part != 'names'):
                faults.append('seed %d: %s changed, and %d trees are dumped' % (seed, part, len(trees) - had))
    return faults, hashlib.sha256(repr((texts, sorted(parts.items()), root_value)).encode()).hexdigest()[:16]


def results(home, seeds, cut):
    for name in ('rewrite', 'scan'):
        sys.modules.pop(name, None)
    rewrite = importlib.import_module('rewrite')
    cut_key(rewrite, cut)
    shutil.rmtree(home, ignore_errors=True)
    made = [result_faults(rewrite, home / str(seed), seed, cut) for seed in seeds]
    faults = [fault for wrong, _ in made for fault in wrong]
    print('inputs: ' + ' '.join(digest for _, digest in made), flush=True)
    return '\n'.join(faults[:4] + ['a result is made again for each changed part, and only then: %s'
                                   % ('no' if faults else 'yes')])


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    seeds = [int(one) for one in Path(sys.argv[3]).read_text(encoding='utf-8').split()]
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    rewrite = importlib.import_module('rewrite')
    for number, line in enumerate(sys.stdin):
        kind, *rest = line.split()
        print('row %d:' % (number + 1), flush=True)
        print(eachless(rewrite, case / str(number), seeds, bool(rest)) if kind == 'eachless' else
              results(case / str(number), seeds, rest[0] if rest else ''), flush=True)
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()

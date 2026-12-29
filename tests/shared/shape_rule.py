# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import concurrent.futures
import hashlib
import json
import os
import random
import shutil
import sys
from pathlib import Path

import oracle

# The rule of the key of a compile: for a drawn project of sources, headers, macros and -D flags, and a drawn copy
# of it in a tree with a changed source, and in half of the seeds a changed header too, the command that shaped of
# build.py gives each source preprocesses to the same text as the whole command: each -D of the artifact, and the
# path and the folders of the tree.
# A source of the tree that compiles from the project names its file in the project, as by __FILE__. So the rule
# reads each path of the tree as its path in the project.
# The rule of the keys. Each seed draws a project of an archive, a library and a program, and graphed makes its graph.
# The key of a step is the digest of its command, of the path and the bytes of each file of it, and of the keys of the
# steps that it uses, as zig makes it. zig also has the headers that the last compile read. The model does not count
# them, since they tell nothing of a new header. Then the rule changes 1 thing at a time: a source, a header, a new header
# that hides another one, a library that no step makes, a source that only the link compiles, its header, and a flag. The
# key of an artifact changes if, and only if, the artifact reads the thing, also through the archive that it links. A
# changed copy of 1 source gives a new key only to the artifacts that read it, and each other one keeps its key.
# object leaves 1 object of each link out of the key, library leaves out the files that no step makes, runtime the headers
# of the link, hidden the headers of a compile, and output gives each link the path of its output.
# Each line of the input names a mode. kept runs build.py as it is. Each other mode cuts one part of shaped:
# named drops each -D that the scan finds, tree takes no file of the tree as changed, system keeps no -D for the
# headers of the system, and inputs drops the -D flags of an artifact with inputs too. The rule counts its reach: the
# -D flags that it drops, the sources that leave the tree, the -D flags that system_read keeps, and the sources of an
# artifact with inputs that read a header of an input folder. It also counts the seeds that fail: since each seed
# changes a source that it compiles, the cut tree fails in every seed. Each seed has an artifact with inputs whose
# source reads SHAPE_G only in a header of its input folder, so the cut inputs fails in every seed too.
# Each seed also has an artifact in the tree whose source includes SHAPE_I, and whose -D gives SHAPE_I the header
# that the tree changes. given gives reach no -D, so the source leaves the tree, and the cut fails in every seed.
# The rule counts the compiles of that artifact that stay in the tree.
# The line of the claim does not name the mode. Its count is that of the fails, and in kept also of the kinds that no
# seed reached. A cut counts only if it reaches the kinds of PROOF and fails in its own way, so in every seed if PROOF
# says so. Else it counts 0, and --break tells it. A cut stops at the first seed that proves it. kept runs each seed.
# The texts of zig come from the store of oracle.py, so the runs of 1 build folder share them.
# The headers of zig name MA to MD and MG, so system_read keeps them: the macros of the project have other names.
MACROS = ('SHAPE_A', 'SHAPE_B', 'SHAPE_C', 'SHAPE_D')
DEFINES = ('SHAPE_A=1', 'SHAPE_B=2', 'SHAPE_C', 'SHAPE_D=4', 'MK_TAIL=1', 'NDEBUG')
FED = 'src/fed.c'
GIVEN = 'own/given.c'
COUNT = 4
PROOF = {'named': (('drops',), False), 'tree': (('moves',), True), 'system': (('drops',), False),
         'inputs': (('drops', 'fed'), True), 'given': (('moves',), True), 'object': (('keys',), True),
         'library': (('keys',), True), 'runtime': (('keys',), True), 'hidden': (('keys',), True), 'output': (('keys',), True)}
KEYED = ('object', 'library', 'runtime', 'hidden', 'output')
PROJECT = '''[project]
name = "keys"
targets = ["x86_64-linux-gnu", "aarch64-linux-gnu", "aarch64-macos", "x86_64-windows-gnu", "aarch64-windows-gnu"]
[kinds.tool]
output = "{name}"
each = { run = ["{zig}", "cc", "-c", "{defines}", "{include}", "{flags}", "{source}", "-o", "{object}"] }
steps = [{ run = ["{zig}", "cc", "{objects}", "{link}", "{flags}", "{defines}", "{include}", "{runtime}", "-o", "{output}"] }]
'''


def drawn_file(draw, name, others):
    lines = ['#pragma once'] if name.endswith('.h') else []
    for at in range(draw.randint(1, 5)):
        pick = draw.randrange(7)
        tag = '%s_%d' % (name.replace('.', '_'), at)
        if pick == 0 and others:
            lines.append('#include "%s"' % draw.choice(others))
        elif pick == 1:
            lines += ['#ifdef %s' % draw.choice(MACROS), 'int v_%s = 1;' % tag, '#endif']
        elif pick == 2:
            lines.append('int w_%s = %s;' % (tag, draw.choice(MACROS)))
        elif pick == 3:
            lines += ['#define MAKE_%s(x) x##_TAIL' % tag, '#if MAKE_%s(MK)' % tag, 'int p_%s = 1;' % tag, '#endif']
        elif pick == 4 and draw.random() < 0.3 and others:
            lines += ['#define NAMED_%s "%s"' % (tag, draw.choice(others)), '#include NAMED_%s' % tag]
        elif pick == 5:
            lines += ['#include <assert.h>', 'static inline void a_%s(int x) { assert(x); }' % tag]
        else:
            lines.append('int plain_%s;' % tag)
    return '\n'.join(lines) + '\n'


def drawn(seed, home):
    draw = random.Random(seed)
    shutil.rmtree(home, ignore_errors=True)
    headers = ['h%d.h' % n for n in range(COUNT)]
    for top in ('src', 'include'):
        (home / top).mkdir(parents=True)
    for name in headers:
        (home / 'include' / name).write_text(drawn_file(draw, name, [one for one in headers if one != name]),
                                            encoding='utf-8')
    for n in range(COUNT):
        (home / 'src' / ('c%d.c' % n)).write_text(drawn_file(draw, 'c%d.c' % n, headers), encoding='utf-8')
    defines = ['-D' + one for one in DEFINES if draw.random() < 0.6]
    # The digest of the drawn values holds no name of the seed or of its folder.
    made = [one.read_text(encoding='utf-8') for top in ('src', 'include') for one in sorted((home / top).iterdir())]
    digest = hashlib.sha256(repr((made, defines)).encode()).hexdigest()[:16]
    tree = home / 'build' / 'fail' / 'tree'
    for top in ('src', 'include'):
        shutil.copytree(home / top, tree / top)
    sources, headers = sorted((tree / 'src').glob('*.c')), sorted((tree / 'include').glob('*.h'))
    for changed in [draw.choice(sources)] + ([draw.choice(headers)] if draw.random() < 0.5 else []):
        changed.write_text(changed.read_text(encoding='utf-8') + 'int changed_%d;\n' % seed, encoding='utf-8')
    (home / 'gen').mkdir()
    (home / 'gen' / 'g.h').write_text('#pragma once\nint g_gen = SHAPE_G;\n', encoding='utf-8')
    (home / FED).write_text('#include "g.h"\nint fed_%d;\n' % seed, encoding='utf-8')
    (home / 'own').mkdir()
    (home / GIVEN).write_text('#ifndef SHAPE_I\n#define SHAPE_I "i1.h"\n#endif\n#include SHAPE_I\nint given_%d;\n'
                              % seed, encoding='utf-8')
    for name in ('i1.h', 'i2.h'):
        (home / 'own' / name).write_text('int %s;\n' % name.replace('.', '_'), encoding='utf-8')
    shutil.copytree(home / 'own', tree / 'own')
    (tree / 'own' / 'i2.h').write_text('int i2_h;\nint changed_given_%d;\n' % seed, encoding='utf-8')
    return defines, tree, digest


def preprocessed(store, jobs, memo):
    # Each job is a home and the flags of 1 command. The rule runs the new jobs at the same time, since each zig cc
    # -E uses most of its time to start.
    todo = sorted({job for job in jobs} - set(memo))

    def one(job):
        return oracle.stored(store, Path(job[0]), job[1], ['-E', '-P'] + list(job[1]))[0]
    with concurrent.futures.ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        memo.update(zip(todo, pool.map(one, todo)))
    return [memo[job] for job in jobs]


def checked(build, scan, store, home, seed, memo, counts):
    defines, tree, digest = drawn(seed, home)
    plain = ['src/c%d.c' % n for n in range(COUNT)]
    clean = {'root': home.as_posix(), 'sources': plain, 'plain': plain, 'include': ['-Iinclude'],
             'plain_include': ['-Iinclude'], 'flags': [], 'defines': defines, 'inputs': [], 'zig': store['zig']}
    copied = dict(clean, sources=[(tree / one).as_posix() for one in plain],
                  include=['-I' + (tree / 'include').as_posix()], tree=tree.as_posix())
    fed = dict(clean, sources=[FED], plain=[FED], defines=defines + ['-DSHAPE_G=7'], inputs=['gen'])
    given = dict(copied, sources=[(tree / GIVEN).as_posix()], plain=[GIVEN], defines=defines + ['-DSHAPE_I="i2.h"'])
    shape = {}
    found = []
    for mine in (clean, copied, fed, given):
        for number in range(len(mine['sources'])):
            source, include, kept, _ = build.shaped(mine, number, shape)
            counts['drops'] += len(mine['defines']) - len(kept)
            counts['moves'] += source != mine['sources'][number]
            reached = build.reach(scan.full(home), source, include, shape)
            counts['system'] += sum(1 for one in kept if scan.system_read(one, store['zig']) and reached is not None
                                    and not scan.macro_used(one, reached, shape))
            counts['fed'] += bool(mine['inputs'])
            counts['given'] += mine is given and source == mine['sources'][number]
            found.append((mine, number, source, include, kept))
    jobs = []
    for mine, number, source, include, kept in found:
        fed_flags = ['-I' + one for one in mine['inputs']]
        jobs += [(str(home), tuple(mine['include'] + fed_flags + mine['defines'] + [mine['sources'][number]])),
                 (str(home), tuple(include + fed_flags + kept + [source]))]
    texts = preprocessed(store, jobs, memo)
    failed = []
    for (mine, number, source, include, kept), whole, given in zip(found, texts[0::2], texts[1::2]):
        if given.replace(tree.as_posix() + '/', '') != whole.replace(tree.as_posix() + '/', ''):
            failed.append('seed %d: %s in %s: the command with %s gives another text than the whole command'
                          % (seed, mine['plain'][number], 'the tree' if 'tree' in mine else 'the project',
                             ' '.join([source] + include + kept)))
    return failed, digest


def drawn_links(seed, home):
    # Each source includes 1 header, and h0.h includes h1.h. Each artifact has 1 source of its own or more.
    draw = random.Random(seed)
    shutil.rmtree(home, ignore_errors=True)
    for folder in ('.toolchain', 'src', 'include', 'early', 'own'):
        (home / folder).mkdir(parents=True)
    texts = {'include/h%d.h' % n: 'int h%d_%d;\n' % (n, draw.randrange(99)) for n in range(3)}
    texts['include/h0.h'] += '#include "h1.h"\n'
    texts.update({'own/run.c': '#include "run.h"\n', 'own/run.h': 'int run_h;\n', 'own/given.a': 'a library\n'})
    of = {'src/s%d.c' % n: draw.randrange(3) for n in range(6)}
    texts.update({name: '#include "h%d.h"\nint s_%d;\n' % (header, draw.randrange(99)) for name, header in of.items()})
    names = draw.sample(sorted(of), 6)
    made = {'lib.a': names[:draw.randint(1, 2)], 'mod': names[2:4] + names[:draw.randint(0, 1)], 'prog': names[4:]}
    text = PROJECT
    for name, sources in made.items():
        text += '\n[[artifact]]\nname = "%s"\nkind = "tool"\nsources = [%s]\ninclude = ["early", "include"]\n' % (
            name, ', '.join('"%s"' % one for one in sources))
        text += 'link = ["{out}/lib.a", "{root}/own/given.a"]\n' if name == 'prog' else ''
    texts['.toolchain/project.toml'] = text
    for name, one in texts.items():
        (home / name).write_text(one, encoding='utf-8')
    reads = {name: {'own/run.c', 'own/run.h', *sources, *('include/h%d.h' % of[one] for one in sources)}
             for name, sources in made.items()}
    for name in made:
        reads[name] |= {'include/h1.h'} if 'include/h0.h' in reads[name] else set()
    reads['prog'] |= reads['lib.a'] | {'own/given.a'}
    return made, reads, hashlib.sha256(repr(sorted(texts.items())).encode()).hexdigest()[:16]


def readied(build, home):
    saved, sys.argv = sys.argv, ['build.py', '--root', str(home)]
    try:
        return build.ready(build.shared.arguments(), True)
    finally:
        sys.argv = saved


def keys_of(build, home, ready, tree=None, flags=()):
    (config, values), saved, given = ready, build.run, []
    build.run = lambda argv, root, env=None: given.append(argv)
    values = dict(values, runtime=['own/run.c'], out=(home / 'build' / (tree or 'here')).as_posix())
    config['kinds']['tool']['flags'] = list(flags)
    try:
        build.graphed(config, values, build.artifacts(config), tree and home / 'build' / tree / 'tree')
    finally:
        build.run = saved
    path = next(one[len('-Dgraph='):] for one in given[-1] if one.startswith('-Dgraph='))
    keys, found = {}, {}
    for step in json.loads(Path(path).read_text(encoding='utf-8'))['steps']:
        whole = hashlib.sha256(step['program'].encode())
        for one in step['args']:
            held = {'file': lambda value: (home / value).read_bytes(), 'input': lambda value: (home / value).read_bytes(),
                    'made': lambda value: keys[value], 'folder': lambda value: keys[value]}.get(one['kind'], lambda value: b'')
            whole.update(b'\0'.join((one['kind'].encode(), one['prefix'].encode(),
                                     one['value'].encode() if one['kind'] not in ('made', 'folder') else b'', held(one['value']))))
        keys[step['name']] = whole.digest()
        found[step.get('install')] = keys[step['name']]
    return found


def linked_checked(build, home, seed, counts):
    made, reads, digest = drawn_links(seed, home)
    ready = readied(build, home)
    first, failed = keys_of(build, home, ready), []

    def judge(what, read, found):
        wrong = sorted(name for name in made if (found[name] != first[name]) != (name in read))
        counts['keys'] += len(made)
        failed.extend('seed %d: %s: the key of %s is %s' % (seed, what, name, 'the same' if name in read else 'new')
                      for name in wrong)

    if keys_of(build, home, ready) != first:
        failed.append('seed %d: 2 graphs of 1 project have other keys' % seed)
    judge('another flag', set(made), keys_of(build, home, ready, flags=['-O1']))
    tree, changed = home / 'build' / 'fail' / 'tree', made['mod'][0]
    for top in ('src', 'include'):
        shutil.copytree(home / top, tree / top)
    (tree / changed).write_text((tree / changed).read_text(encoding='utf-8') + 'int changed;\n', encoding='utf-8')
    judge('a changed copy of ' + changed, {name for name in made if changed in reads[name]}, keys_of(build, home, ready, 'fail'))
    for name in sorted({one for read in reads.values() for one in read}):
        # A new file of early hides the header of include. Each other file gets 1 more line.
        hides = [home / 'early' / Path(name).name] if name.startswith('include/') else []
        for path in [home / name] + hides:
            text = path.read_bytes() if path.is_file() else None
            path.write_bytes((text or b'int hides;\n') + b'int more;\n')
            judge('a new ' * (text is None) + path.relative_to(home).as_posix(),
                  {one for one in made if name in reads[one]}, keys_of(build, home, ready))
            path.write_bytes(text) if text is not None else path.unlink()
    return failed, digest


def cut(build, scan, mode):
    if mode == 'object':
        linked = build.linked
        build.linked = lambda mine, command, objects, *more: (lambda argv, besides: (
            [one[len(build.MADE):] if one == build.MADE + objects[0] else one for one in argv], besides))(
                *linked(mine, command, objects, *more))
    if mode == 'library':
        linked = build.linked
        build.linked = lambda *given: (lambda argv, besides: (
            [one[len(build.READ):] if one.endswith('given.a') else one for one in argv], besides))(*linked(*given))
    if mode == 'runtime':
        linked = build.linked
        build.linked = lambda *given: (linked(*given)[0], [])
    if mode == 'hidden':
        whole = build.shaped
        build.shaped = lambda *given: (*whole(*given)[:3], [])
    if mode == 'output':
        build.lone = lambda kind: None
    if mode == 'named':
        scan.macro_used = lambda flag, files, memo: False
    if mode == 'tree':
        build.changed_in = lambda root, tree, memo: set()
    if mode == 'system':
        scan.system_read = lambda flag, zig: False
    if mode == 'inputs':
        whole = build.shaped
        build.shaped = lambda mine, number, memo: whole(dict(mine, inputs=[]), number, memo)
    if mode == 'given':
        reach = build.reach
        build.reach = lambda root, source, flags, memo: reach(root, source, [one for one in flags
                                                                     if not one.startswith('-D')], memo)


def proven(mode, failed, counts):
    return mode != 'kept' and bool(failed) and all(counts[kind] for kind in PROOF[mode][0])


def main():
    root, zig, work = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[4])
    seeds = [int(one) for one in Path(sys.argv[3]).read_text(encoding='utf-8').split()]
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import build
    import scan
    kept = (scan.macro_used, build.changed_in, scan.system_read, build.shaped, build.reach, build.linked, build.lone)
    memo, store = {}, oracle.opened(zig, Path(sys.argv[5]) / 'shape' / 'oracle')
    for number, line in enumerate(sys.stdin):
        mode = line.strip()
        print('row %d:' % (number + 1), flush=True)
        scan.macro_used, build.changed_in, scan.system_read, build.shaped, build.reach, build.linked, build.lone = kept
        cut(build, scan, mode)
        counts, failed, failing = {'drops': 0, 'moves': 0, 'system': 0, 'fed': 0, 'given': 0, 'keys': 0}, [], 0
        digests = []
        for seed in seeds:
            if proven(mode, failed, counts):
                break
            found, digest = checked(build, scan, store, work / 'shape' / str(seed), seed, memo, counts) \
                if mode not in KEYED else ([], '')
            if mode == 'kept' or mode in KEYED:
                more, drawn_too = linked_checked(build, work / 'links' / str(seed), seed, counts)
                found, digest = found + more, digest + drawn_too
            failed, failing = failed + found, failing + bool(found)
            digests.append(digest)
        for one in failed[:3]:
            print(one)
        print('the shape rule, %s: %d seeds, %d fail in %d seeds, reach: %d drops, %d moves, %d system keeps, %d fed, '
              '%d given, %d keys' % (mode, len(digests), len(failed), failing, counts['drops'], counts['moves'],
                            counts['system'], counts['fed'], counts['given'], counts['keys']))
        needed, every = PROOF.get(mode, (tuple(counts), False))
        missed = sum(not counts[kind] for kind in needed)
        if mode == 'kept':
            fails = len(failed) + missed
        else:
            fails = 0 if missed or failing < (len(digests) if every else 1) else len(failed)
        print('inputs: ' + ' '.join(digests))
        print('the shape rule: %d seeds, %d fail' % (len(digests), fails))
        print('row %d done' % (number + 1))
        print('', flush=True)


if __name__ == '__main__':
    main()

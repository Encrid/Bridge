# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import argparse
import os
import shutil
from pathlib import Path
from unittest import mock

# The rules of 2 parts of the toolchain, with builds and runs that do nothing.
# trees: each seed draws cases, which of them state a call that fails, and the options. The model gives the trees that
# --build makes. It also stops the leaks pass at a drawn phase. The pass must tell each phase that ended, and the
# report must tell its time also when it stops the run. A case can also end by its time limit: then --branches and
# --leaks name it and give no report.
# caches: each seed draws the local file of a tree and the variables of a user. The model gives the 2 caches of zig, or
# the refusal. The tree can also have a file with a word of the machine, and a page with that word. The model gives what
# text.py says of the page.
FAILS = ('fail', 'sweep', 'hold')
NO_REPORT = 'status 1: runs.py: %s: no report, because a case that its time limit ends runs only a part of the code: %s'
PHASES = ('the preparation', 'the trees', 'the rewrite', 'the build of the counted tree', 'the cases', 'the report')
NAMES = ('ZIG_GLOBAL_CACHE_DIR', 'ZIG_LOCAL_CACHE_DIR')
FILE = '.toolchain/config/toolchain.local.toml: zig_global_cache '
REFUSED = {
    'relative': 'is mine, a relative path: write the absolute path of a folder',
    'empty': 'is empty: write the path of a folder, or remove the key', 'number': 'is a text, the path of a folder',
    'home': 'names %s, which is the home folder or in a cache folder of the user: write a folder outside them',
    'cache': 'names %s, which is the home folder or in a cache folder of the user: write a folder outside them',
    'file': 'names %s, which is a file and not a folder'}
TREES = {
    'flipped': (('for use in ((case, made_false(case)) if both or', 'for use in ((case,) if both or'),),
    'picked': (('chosen_groups(config, groups, args) if groups else groups, True)', 'groups, True)'),),
    'swept': (("            if use.get('fail') or use.get('sweep')", "            if use.get('fail')"),),
    'branches': (("(args.branches, 'branches', probed_tree)", "(False, 'branches', probed_tree)"),),
    'leaks': (("(args.leaks, 'leaks', counted_tree)", "(False, 'leaks', counted_tree)"),),
    'silent': (("    finally:\n        phases.done('the report')\n", "    finally:\n        pass\n"),),
    'passed': (("    finally:\n        phases.done('the report')\n",
                "    except ValueError:\n        pass\n    phases.done('the report')\n"),),
    'unclaimed': (('if UNCLAIMED in line', 'if False'),),
    'claimed twice': (('for line in dict.fromkeys(line for', 'for line in list(line for'),),
    'late branches': (("    whole('--branches', late)\n", ''),),
    'late leaks': (("    whole('--leaks', late)\n", ''),),
    'late text': (('how.startswith(UNENDED)', "how.startswith('ends')"),),
    'late wrote': (('for one in (late, wrote) if one', 'for one in (wrote, late) if one'),),
}
CACHES = {
    'unset': (('    os.environ.update(caches_of(config, args.root, given))\n', ''),),
    'unmade': (('        shared.cache_made(given)\n', '        pass\n'),),
    'unread': (('    given = shared.local(shared.HERE)\n', '    given = None\n'),),
    'wordless': (('        words.update(table[\'words\'])\n', '        pass\n'),),
    'own': (("shared.caches(shared.HERE, config['build']['cache'], given)", "shared.caches(root, 'cache', given)"),),
}


def drawn_cases(draw):
    cases = []
    for at in range(draw.randint(1, 5)):
        case = {'name': 'case-%d' % at, 'claims': {'status': 0}, 'false': {'claims': {'status': 1}}}
        for one in (case, case['false']):
            if draw.random() < 0.15:
                one[draw.choice(FAILS)] = {'malloc': 1}
        cases.append(case)
    picks = draw.sample(range(len(cases)), draw.randint(1, len(cases))) if draw.random() < 0.6 else []
    return cases, picks, draw.random() < 0.4, draw.random() < 0.4, draw.choice((None, *PHASES)), draw.choice((None, None, 'a late case')), \
        draw.random() < 0.5


def pass_told(test, tell, folder, stop, late):
    values = {'root': str(folder), 'build': str(folder / 'build'), 'target': 'here', 'system': 'here'}

    def step(name, gives):
        def ran(*given, **named):
            return test.die('stopped at ' + name) if name == stop else gives
        return ran
    args = argparse.Namespace(broken=False, toolchain=False, copies=None, rounds=None, branches=False, part=None,
                              group=None, k=None, workers=1)
    with mock.patch.multiple(test.build, ready=step(PHASES[0], ({'test': {}}, values)), made=step(PHASES[3], [])), \
            mock.patch.multiple(test.leaks, listed=step('', ({}, {})), reported=step(PHASES[5], None)), \
            mock.patch.multiple(test.fail, listed=step('', {})), \
            mock.patch.multiple(test.rewrite, each=step(PHASES[1], []), copy_area=step(PHASES[2], None),
                                settled=step('', None)), \
            mock.patch.multiple(test, groups_of=step('', []), test=step(PHASES[4], ([], late))):
        return tell(lambda: test.tallied(args), [])


def late_told(test, tell, late, wrote):
    # A run of 1 case that fails: the real test names it if its time limit ended it, also if it wrote into the output.
    config, named = {'test': {'timeout': 3}}, []
    run = [(None if late else 1, '')], [], {test.WROTE: ['a file'] * wrote}

    def one(*given, **more):
        return [('a late case', False, test.stopped(config, run) or 'differs')], run[0]
    with mock.patch.object(test, 'one', one):
        tell(lambda: named.extend(test.test(config, {}, {}, [('group', [{'name': 'a late case'}])], False, False, 1)), [])
    return named[1]


def unclaimed_told(test, tell):
    # A case that passes has 2 equal lines and 1 other line for a claim that it cannot make. The log has each line 1 time.
    # The fault states no such line as it is, or the log of --break would have it as a claim of this case.
    said = 'one: not claimed: a\ntwo\none: not claimed: a\nthree: not claimed: b\n'
    got = tell(lambda: test.told([('a case', True, 'as written')], [(0, said)], False), [])
    return got, ['a case: as written', '  one: not claimed: a', '  three: not claimed: b']


def branches_told(test, tell, folder, late):
    args = argparse.Namespace(broken=False, toolchain=False, copies=None, rounds=None, part=None, group=None, workers=1)
    values = {'out': str(folder), 'build': str(folder / 'build'), 'system': 'here'}
    with mock.patch.multiple(test, probed_tree=lambda args: ({}, values, ({}, {}), {}, []),
                             test=lambda *given, **named: ([], late)), \
            mock.patch.object(test.branches, 'reported', lambda *given: print('a report')), \
            mock.patch.dict(os.environ):
        return tell(lambda: test.measured(args), [])


def trees(test, tell, folder, given, reach):
    cases, picks, branches, leaks, stop, late, wrote = given
    want_late, late = [late] * bool(late), late_told(test, tell, late, wrote)
    ends = want_late and stop in (None, PHASES[5])
    made = []

    def changed(args, run, write, prepared=None, phases=None):
        made.append(run)
        return None, {}, None, {}, []
    args = argparse.Namespace(part=None, group=None, k=['case-%d' % at for at in picks] or None, broken=False,
                              branches=branches, leaks=leaks)
    with mock.patch.multiple(test, changed=changed, groups_of=lambda config, values, folder: [('group', cases)]):
        said = test.trees_built(args, {}, {})
    kept = [case for at, case in enumerate(cases) if at in picks or not picks]
    fails = any(name in one for case in kept for one in (case, case['false']) for name in FAILS)
    want = ['fail'] * fails + ['branches'] * branches + ['leaks'] * leaks
    reach['a fail tree'] += fails
    reach['a fail case that no -k names'] += not fails and any(
        name in one for case in cases for one in (case, case['false']) for name in FAILS)
    faults = [] if made == want and said == (', and the trees ' + ', '.join(want) if want else '') else [
        '--build makes %s and says %s, and the model has %s' % (made, said, want)]
    told, claims = unclaimed_told(test, tell)
    faults += [] if told == claims else [
        'a claim that is not made gives the log %s' % str(told).replace('not claimed: ', 'no claim of ')]
    faults += [] if late == want_late else ['the cases that a limit ended are %s, and not %s' % (late, want_late)]
    got = pass_told(test, tell, folder, stop, late)
    ended = PHASES[:5] if ends else PHASES[:PHASES.index(stop)] if stop not in (None, PHASES[5]) else PHASES
    lines = ['the leaks pass: %s took' % name for name in ended]
    lines += [NO_REPORT % ('--leaks', want_late[0])] if ends else ['status 1: runs.py: stopped at ' + stop] if stop else []
    reach['a report that stops'] += stop == PHASES[5] and not ends
    reach['a case that its limit ends'] += bool(ends)
    reach['such a case that wrote into the output'] += bool(want_late) and wrote
    told = branches_told(test, tell, folder, late)
    faults += [] if told == [NO_REPORT % ('--branches', want_late[0]) if want_late else 'a report'] else ['--branches says %s' % told]
    same = len(got) == len(lines) and all(a.startswith(b) for a, b in zip(got, lines))
    return faults + ([] if same else ['a stop at %s: the pass says %s' % (stop, got)])


def drawn_file(draw):
    kind = draw.choice(('folder', 'folder', 'folder', 'there', 'none', 'no key', *REFUSED))
    return kind, draw.choice(('', 'a b', 'deep/er')), [draw.choice(('', 'mine')) for _ in NAMES], \
        draw.choice((None, '', 'better')), draw.choice(('quagga', 'Quagga', 'quaggas', 'better'))


def worded(text, tell, folder, new, word, reach):
    # The page has a word. The file of the machine is not there, or it retires quagga, with or without a new word.
    if new is not None:
        (folder / '.toolchain' / 'words.local.toml').write_text('[words]\nquagga = "%s"\n' % new, encoding='utf-8')
    page, words = '# A page\n\nIt has a %s.\n' % word, {'check': {'retired': {'slow': 'fast'}}}
    got = tell(lambda: print('\n'.join('%d: %s' % one for one in text.retired(page, text.words_of(folder, words)))), [])
    refused = new is not None and word.lower() == 'quagga'
    reach['a word of the machine'] += refused
    want = ["3: '%s' is retired%s" % (word, new and ": write '%s'" % new)] if refused else ['']
    return [] if got == want else ['a page with %s: it says %s, and the model has %s' % (word, got, want)]


def caches(build, tell, folder, given, reach):
    kind, name, users, new, word = given
    root, home = Path(__file__).resolve().parent.parent.parent, Path.home().resolve()
    at = {'home': home, 'cache': home / 'Library' / 'Caches' / 'zig'}.get(kind, folder / 'shared' / name)
    line = {'no key': '', 'number': 'zig_global_cache = 1', 'empty': "zig_global_cache = ' '",
            'relative': "zig_global_cache = 'mine'"}.get(kind, "zig_global_cache = '%s'" % at.as_posix())
    config = folder / '.toolchain' / 'config'
    config.mkdir(parents=True)
    shutil.copy(root / '.toolchain' / 'toolchain.toml', folder / '.toolchain')
    if kind != 'none':
        (config / 'toolchain.local.toml').write_text('[build]\n%s\n' % line, encoding='utf-8')
    if kind in ('there', 'file'):
        at.parent.mkdir(parents=True, exist_ok=True)
        at.write_text('a file', encoding='utf-8') if kind == 'file' else at.mkdir(parents=True, exist_ok=True)
    args = argparse.Namespace(root=root, target=None, debug=False, out=None, set=[], part=None)
    with mock.patch.dict(os.environ, dict(zip(NAMES, users))), mock.patch.object(build.shared, 'HERE', folder), \
            mock.patch.object(build.fetch, 'zig_found', lambda zig: 'zig'):
        got = tell(lambda: build.prepared(args), [])
        seen = [(root / os.environ[one]).resolve() for one in NAMES]
    named, said = kind in ('folder', 'there'), worded(build.beside, tell, folder, new, word, reach)
    reach['a refusal' if kind in REFUSED else 'a folder of the file' if named else 'no folder'] += 1
    if kind in REFUSED:
        want = 'status 1: runs.py: ' + FILE + (REFUSED[kind] % at.as_posix() if '%' in REFUSED[kind] else REFUSED[kind])
        return said + ([] if got == [want] else ['%s: it says %s' % (kind, got)])
    own = folder / 'build' / 'zig-cache'
    want = [at if named else own / 'global', own / 'local']
    faults = [] if not got and seen == want else ['%s: the caches are %s, it says %s' % (kind, seen, got)]
    return said + faults + ([] if kind != 'folder' or at.is_dir() else ['the folder of the file is not there'])


RULES = {
    'trees': ('.toolchain/tools/test.py', drawn_cases, trees, 60, (
        'a fail tree', 'a fail case that no -k names', 'a report that stops', 'a case that its limit ends',
        'such a case that wrote into the output'), TREES),
    'caches': ('.toolchain/tools/build.py .toolchain/tools/text.py', drawn_file, caches, 24, (
        'a refusal', 'a folder of the file', 'no folder', 'a word of the machine'), CACHES)}

# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import argparse

# The rule of the package: no artifact that ships is a cut build or links one. Each seed adds drawn artifacts to those
# of the build, with links in more than 1 spelling, and with or without the flags of the variable aligned. It draws that
# variable too. The model names each fault. The artifacts of the tree itself must add none, with the drawn variable and
# with that of each target of the build.
CUTS = {
    'name': (("'-cut' in artifact['name'] or ", ''),),
    'define': ((" or 'BRIDGE_TEST_BUILD' in artifact.get('defines', [])", ''),),
    'link': (('return any(a.get(', 'return False and any(a.get('),),
    'test': (("a.get('test') or is_cut(a) for", 'is_cut(a) for'),),
    'spelling': (('[0]).resolve()', '[0])'),),
    'outside': (('if not file.is_relative_to(out):', 'if False:'),),
    'stray': (("sys.exit('cut_builds: %s links", "print('cut_builds: %s links"),),
    'tested': (('and flags != wanted:', 'and False:'),),
    'part of them': (('and flags != wanted:', 'and not flags:'),),
    'aligned': (("if not one.get('test') and flags:", 'if False:'),),
    'aligned to a line': (('if ALIGNED not in wanted:', 'if False:'),),
    'ships': (("if not one.get('test') and (", 'if ('),),
}


def drawn(draw):
    added, given = [], draw.choice((FLAGS, FLAGS, FLAGS, FLAGS[:1], FLAGS[1:], []))
    for at in range(draw.randint(0, 5)):
        names = (*range(at), 'bridge', *(('bridge-cut', 'gone') if draw.random() < 0.3 else ()))
        links = [(draw.choice(names), draw.choice(('out', 'out', 'around', 'away')))
                 for _ in range(draw.choice((0, 1, 1, 2)))]
        added.append({'at': at, 'cut': draw.random() < 0.15, 'defines': draw.random() < 0.15,
                      'test': draw.random() < 0.4, 'links': links, 'aligned': draw.choice((0, 0, 1, 2, 2))})
    return {'added': added, 'given': given, 'target': draw.random()}


def name_of(one):
    return 'added-%d%s' % (one['at'], '-cut' if one['cut'] else '')


def artifact_of(one, added, given):
    spelled = {'out': '{out}/%s.a', 'around': '{dist}/away/../scratch/%s.a', 'away': '{out}/../%s.a'}
    flags = ['{quiet}', *(['{aligned}'] if one['aligned'] == 2 else given[:one['aligned']])]
    return {'name': name_of(one), 'kind': 'program', 'test': one['test'], 'flags': flags,
            'defines': ['BRIDGE_BUILDING'] + ['BRIDGE_TEST_BUILD'] * one['defines'],
            'link': [spelled[how] % (name_of(added[to]) if isinstance(to, int) else to) for to, how in one['links']]}


def judged(module, tell, _, one, reach):
    config, values, targets = GIVEN
    added, given, target = one['added'], one['given'], targets[int(one['target'] * len(targets))]
    values, real = {**values, 'aligned': given}, {**values, 'aligned': target[1]}
    lines = ['the variable aligned has no ' + FLAGS[0]] * (FLAGS[0] not in given)
    for one in added:
        flags = len(given) if one['aligned'] == 2 else min(one['aligned'], len(given))
        if one['test']:
            lines += ['a test artifact with no flags of aligned: ' + name_of(one)] * (flags < len(given))
            continue
        lines += ['an artifact of the package with a flag of aligned: ' + name_of(one)] * bool(flags)
        inside = [to for to, how in one['links'] if how != 'away']
        if one['cut'] or one['defines']:
            lines.append('a cut build in the package: ' + name_of(one))
            continue
        if 'gone' in inside:
            lines.append('status 1: cut_builds: %s links the file gone.a of the build output, which names no artifact'
                         % name_of(one))
            reach['a stray link'] += 1
            break
        bad = 'bridge-cut' in inside or any(
            added[to][key] for to in inside if isinstance(to, int) for key in ('test', 'cut', 'defines'))
        reach['a link of a cut'] += bad
        lines += ['a cut build in the package: ' + name_of(one)] * bad
    reach['none ships'] += not lines
    got = tell(lambda: module.faults_of(config + [artifact_of(one, added, given) for one in added], values), [])
    told = tell(lambda: module.faults_of(config, real), [])
    return ['it says %s, and the model has %s' % (got, lines)] * (got != lines) \
        + ['with the flags of %s it says %s' % (target[0], told)] * bool(told)


GIVEN = []
FLAGS = ['-falign-functions=64', '-falign-loops=64']


def prepared(root, target):
    import build
    import fetch
    config, values = build.prepared(argparse.Namespace(root=root, target=target, debug=False, out=None, set=[],
                                                       part=None))
    fetch.sources(config, values, False)
    GIVEN[:] = build.artifacts(config), values, [(name, one.get('aligned', [])) for name, one in
                                                 sorted(config['targets'].items())]


RULES = {'shipped': ('tests/shared/cut_builds.py', drawn, judged, 120, (
    'a stray link', 'a link of a cut', 'none ships'), CUTS)}

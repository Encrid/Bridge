# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import argparse
import tomllib

# The rule of the package: no artifact that ships is a cut build or links one. Each seed adds drawn artifacts to those
# of artifacts.toml, with links in more than 1 spelling, and with or without the flags of the variable aligned. The
# model names each fault. The artifacts of the tree itself must add none.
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
    'ships': (("if not one.get('test') and (", 'if ('),),
}


def drawn(draw):
    added = []
    for at in range(draw.randint(0, 5)):
        names = (*range(at), 'bridge', *(('bridge-cut', 'gone') if draw.random() < 0.3 else ()))
        links = [(draw.choice(names), draw.choice(('out', 'out', 'around', 'away')))
                 for _ in range(draw.choice((0, 1, 1, 2)))]
        added.append({'at': at, 'cut': draw.random() < 0.15, 'defines': draw.random() < 0.15,
                      'test': draw.random() < 0.4, 'links': links, 'aligned': draw.choice((0, 0, 1, 2, 2))})
    return added


def name_of(one):
    return 'added-%d%s' % (one['at'], '-cut' if one['cut'] else '')


def artifact_of(one, added):
    spelled = {'out': '{out}/%s.a', 'around': '{dist}/away/../scratch/%s.a', 'away': '{out}/../%s.a'}
    flags = ['{quiet}', *(['{aligned}'] if one['aligned'] == 2 else GIVEN[1]['aligned'][:one['aligned']])]
    return {'name': name_of(one), 'kind': 'program', 'test': one['test'], 'flags': flags,
            'defines': ['BRIDGE_BUILDING'] + ['BRIDGE_TEST_BUILD'] * one['defines'],
            'link': [spelled[how] % (name_of(added[to]) if isinstance(to, int) else to) for to, how in one['links']]}


def judged(module, tell, _, added, reach):
    config, values = GIVEN
    lines = []
    for one in added:
        flags = len(values['aligned']) if one['aligned'] == 2 else min(one['aligned'], len(values['aligned']))
        if one['test']:
            lines += ['a test artifact with no flags of aligned: ' + name_of(one)] * (flags < len(values['aligned']))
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
    got = tell(lambda: module.faults_of(config + [artifact_of(one, added) for one in added], values), [])
    return [] if got == lines else ['it says %s, and the model has %s' % (got, lines)]


GIVEN = []


def prepared(root, target):
    import build
    import fetch
    config, values = build.prepared(argparse.Namespace(root=root, target=target, debug=False, out=None, set=[],
                                                       part=None))
    fetch.sources(config, values, False)
    path = root / '.toolchain' / 'config' / 'artifacts.toml'
    GIVEN[:] = tomllib.loads(path.read_text(encoding='utf-8'))['artifact'], {**values, 'aligned': ['-fa', '-fb']}


RULES = {'shipped': ('tests/shared/cut_builds.py', drawn, judged, 120, (
    'a stray link', 'a link of a cut', 'none ships'), CUTS)}

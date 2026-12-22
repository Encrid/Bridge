# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import argparse
import sys
import tomllib
from pathlib import Path, PurePosixPath

MODES = ('real', 'link', 'renamed', 'unlinked', 'stray')


def is_cut(artifact):
    defines = artifact.get('defines', [])
    return '-cut' in artifact['name'] or any(
        d.startswith('BRIDGE_CUT_') for d in defines)


def links_test(artifact, named, values):
    """True when the artifact links a test or cut artifact of the build. A link under {out} is expanded, and its file
    names the artifact; a link outside {out} is not of this build. A link under {out} that names no artifact stops."""
    import shared
    linked = []
    for path in [p for p in artifact.get('link', []) if p.startswith('{out}/')]:
        name = PurePosixPath(shared.expanded([path], values)[0]).name.split('.')[0]
        if name not in named:
            print('cut_builds.py: %s links the file %s of the build output, which names no artifact'
                  % (artifact['name'], PurePosixPath(path).name))
            sys.exit(2)
        linked.append(named[name])
    return any(a.get('test') or is_cut(a) for a in linked)


def staged(config, mode):
    """Adds the artifacts of a mode: link ships a program that links bridge-cut; renamed ships one that links a test
    archive with a cut define and no -cut in its name; stray ships one that links a file of no artifact; unlinked ships
    the program with no link."""
    artifacts = config.setdefault('artifact', [])
    if mode == 'renamed':
        artifacts.append({'name': 'bridge-relay-undescribed', 'kind': 'archive', 'test': True,
                          'defines': ['BRIDGE_BUILDING', 'BRIDGE_CUT_UNDESCRIBED', 'BRIDGE_TEST_BUILD']})
    if mode != 'real':
        link = {'link': ['{out}/bridge-cut{library}'], 'renamed': ['{out}/bridge-relay-undescribed.a'],
                'stray': ['{out}/bridge-gone.a']}.get(mode, [])
        artifacts.append({'name': 'seam-shipped', 'kind': 'program', 'link': link})
    return artifacts


def main(root, target, path, mode):
    if mode not in MODES:
        print('cut_builds.py: no mode %s: the modes are %s' % (mode, ', '.join(MODES)))
        sys.exit(2)
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import build
    _, values = build.prepared(argparse.Namespace(root=root, target=target, debug=False, out=None, set=[], part=None))
    with open(path, 'rb') as file:
        artifacts = staged(tomllib.load(file), mode)
    named = {a['name']: a for a in artifacts}
    shipped = [a['name'] for a in artifacts
               if not a.get('test') and (is_cut(a) or links_test(a, named, values))]
    for name in shipped:
        print('a cut build in the package: %s' % name)
    print('cut builds in the package: %d' % len(shipped))


if __name__ == '__main__':
    main(Path(sys.argv[1]), sys.argv[2], sys.argv[3], sys.argv[4] if len(sys.argv) > 4 else 'real')

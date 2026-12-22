# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import sys
import tomllib
from pathlib import PurePosixPath

MODES = ('real', 'link', 'renamed', 'unlinked')


def is_cut(artifact):
    defines = artifact.get('defines', [])
    return '-cut' in artifact['name'] or any(
        d.startswith('BRIDGE_CUT_') for d in defines)


def links_test(artifact, archives):
    """True when the artifact links an archive of the build that is a test artifact or a cut, by the name of the path."""
    linked = [archives.get(PurePosixPath(path).stem) for path in artifact.get('link', [])]
    return any(a and (a.get('test') or is_cut(a)) for a in linked)


def staged(config, mode):
    """Adds the artifacts of a mode: link ships a program that links bridge-cut; renamed ships one that links a test
    archive with a cut define and no -cut in its name; unlinked ships the program with no link."""
    artifacts = config.setdefault('artifact', [])
    if mode == 'renamed':
        artifacts.append({'name': 'bridge-relay-undescribed', 'kind': 'archive', 'test': True,
                          'defines': ['BRIDGE_BUILDING', 'BRIDGE_CUT_UNDESCRIBED', 'BRIDGE_TEST_BUILD']})
    if mode != 'real':
        link = {'link': ['{out}/bridge-cut.a'], 'renamed': ['{out}/bridge-relay-undescribed.a']}.get(mode, [])
        artifacts.append({'name': 'seam-shipped', 'kind': 'program', 'link': link})
    return artifacts


def main(path, mode):
    if mode not in MODES:
        print('cut_builds.py: no mode %s: the modes are %s' % (mode, ', '.join(MODES)))
        sys.exit(2)
    with open(path, 'rb') as file:
        artifacts = staged(tomllib.load(file), mode)
    archives = {a['name']: a for a in artifacts if a.get('kind') == 'archive'}
    shipped = [a['name'] for a in artifacts
               if not a.get('test') and (is_cut(a) or links_test(a, archives))]
    for name in shipped:
        print('a cut build in the package: %s' % name)
    print('cut builds in the package: %d' % len(shipped))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else 'real')

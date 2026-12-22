# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import sys
import tomllib


def is_cut(artifact):
    defines = artifact.get('defines', [])
    return '-cut' in artifact['name'] or any(
        d.startswith('BRIDGE_CUT_') for d in defines)


def main(path):
    with open(path, 'rb') as file:
        config = tomllib.load(file)
    shipped = [a['name'] for a in config.get('artifact', [])
        if not a.get('test') and is_cut(a)]
    for name in shipped:
        print('a cut build in the package: %s' % name)
    print('cut builds in the package: %d' % len(shipped))


if __name__ == '__main__':
    main(sys.argv[1])

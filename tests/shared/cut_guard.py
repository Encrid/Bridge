# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

CUTS = {'bridge-cut': 'src/abi/abi_relay_fields.c', 'bridge-cut-undescribed': 'src/abi/abi_relay_held.c'}


def compile_cut(root, values, artifact, test):
    """Compiles the file of the cut with the defines of its archive. Without test, the define BRIDGE_TEST_BUILD is left out."""
    import shared
    defines = [d for d in artifact['defines'] if test or d != 'BRIDGE_TEST_BUILD']
    include = ['-I' + str(root / path) for path in shared.expanded(artifact['include'], values)]
    with tempfile.TemporaryDirectory() as made:
        done = subprocess.run([values['zig'], 'cc', '-target', values['triple'], '-mcpu=' + values['cpu'], '-std=c23',
                               *shared.expanded(artifact.get('flags', []), values), *include,
                               *['-D' + d for d in defines], '-Wno-unused-command-line-argument', '-c',
                               str(root / CUTS[artifact['name']]), '-o', str(Path(made) / 'cut.o')],
                              capture_output=True, text=True, cwd=root)
    errors = [line.split('error: ', 1)[1] for line in done.stderr.splitlines() if 'error: ' in line]
    print('%s: %s %s' % (artifact['name'], 'refused' if done.returncode else 'built', ' '.join(errors)))


def main():
    root = Path(sys.argv[1])
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import build
    import fetch
    config, values = build.prepared(argparse.Namespace(root=root, target=sys.argv[2], debug=False, out=None, set=[],
                                                       part=None))
    fetch.sources(config, values, False)
    for artifact in build.artifacts(config):
        if artifact['name'] in CUTS and artifact['kind'] == 'archive':
            compile_cut(root, values, artifact, sys.argv[3] == 'test')


main()

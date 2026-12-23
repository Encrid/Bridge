# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

CUTS = {'BRIDGE_CUT_LIST_ITEMS': 'src/abi/abi_relay_fields.c',
        'BRIDGE_CUT_NESTED_STOP': 'src/abi/abi_relay_fields.c',
        'BRIDGE_CUT_UNDESCRIBED': 'src/abi/abi_relay_held.c',
        'BRIDGE_CUT_KEEP_BLOCK': 'src/storage/storage_keep.c',
        'BRIDGE_CUT_RUN_ORDER': 'src/storage/storage_apply.c',
        'BRIDGE_CUT_RESIZE_GENERATION': 'src/storage/storage_apply.c',
        'BRIDGE_CUT_RESIZE_DROPPED': 'src/storage/storage_apply.c',
        'BRIDGE_CUT_DELTA_MODULES_LATE': 'src/storage/storage_delta.c',
        'BRIDGE_CUT_RESIZE_FREED': 'src/storage/storage_list_resize.c'}


def compile_cut(root, values, artifact, cut, test):
    """Compiles the file of one cut with that cut alone: BRIDGE_BUILDING, the cut, and BRIDGE_TEST_BUILD only with test."""
    import shared
    defines = ['BRIDGE_BUILDING', cut] + (['BRIDGE_TEST_BUILD'] if test else [])
    include = ['-I' + str(root / path) for path in shared.expanded(artifact['include'], values)]
    with tempfile.TemporaryDirectory() as made:
        done = subprocess.run([values['zig'], 'cc', '-target', values['triple'], '-mcpu=' + values['cpu'], '-std=c23',
                               *shared.expanded(artifact.get('flags', []), values), *include,
                               *['-D' + d for d in defines], '-Wno-unused-command-line-argument', '-c',
                               str(root / CUTS[cut]), '-o', str(Path(made) / 'cut.o')],
                              capture_output=True, text=True, cwd=root)
    errors = [line.split('error: ', 1)[1] for line in done.stderr.splitlines() if 'error: ' in line]
    print('%s: %s %s' % (cut, 'refused' if done.returncode else 'built', ' '.join(errors)))


def main():
    """Reads rows of a cut and a mode, bare or test, and compiles the cut with the include and flags of its archive."""
    root = Path(sys.argv[1])
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import build
    import fetch
    config, values = build.prepared(argparse.Namespace(root=root, target=sys.argv[2], debug=False, out=None, set=[],
                                                       part=None))
    fetch.sources(config, values, False)
    archives = {cut: a for a in build.artifacts(config) if a['kind'] == 'archive' for cut in a.get('defines', [])
                if cut in CUTS}
    for line in sys.stdin:
        cut, mode = (line.split() + ['', ''])[:2]
        if cut in archives and mode in ('bare', 'test'):
            compile_cut(root, values, archives[cut], cut, mode == 'test')
        else:
            print("cut_guard.py: the row '%s' is not a cut of %s, and bare or test" % (line.strip(), ', '.join(CUTS)))
        print('', flush=True)


main()

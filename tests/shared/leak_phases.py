# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import shutil
import subprocess
import sys
from pathlib import Path

# Runs the leaks pass of test.py with each phase made empty, and prints what the pass says.
PASS = '''
import argparse
import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
import build, fail, leaks, rewrite, test
case = Path(sys.argv[2])
values = {'root': str(case), 'build': str(case / 'build'), 'target': 'here', 'system': 'here'}
config = {'test': {}}
build.ready = lambda args, here=False: (config, values)
build.made = lambda config, values, tree: []
leaks.listed = lambda config, values: ({}, {})
fail.listed = lambda config, values: {}
rewrite.each = lambda config, values, use, tests=False: []
rewrite.copied = lambda root, where, more=(): None
test.groups_of = lambda config, values, folder: []
test.test = lambda *given, **named: None
test.workers_of = lambda args, config: 1
leaks.reported = lambda *given: None
test.tallied(argparse.Namespace(broken=False, toolchain=False, copies=None, rounds=None, branches=False, part=None,
                                group=None, k=None))
'''


def made(root, home):
    tree = home / 'tree'
    shutil.copytree(root / '.toolchain' / 'tools', tree / '.toolchain' / 'tools',
                    ignore=shutil.ignore_patterns('__pycache__'))
    shutil.copy(root / '.toolchain' / 'toolchain.toml', tree / '.toolchain' / 'toolchain.toml')
    return tree


def answer(root, home, line):
    tree = made(root, home)
    tools = tree / '.toolchain' / 'tools'
    if line.strip() == 'cut':
        text = (tools / 'test.py').read_text(encoding='utf-8')
        cut = "    phases.done('the cases')\n"
        if cut not in text:
            sys.exit('leak_phases: test.py has no %r' % cut)
        (tools / 'test.py').write_text(text.replace(cut, '', 1), encoding='utf-8', newline='\n')
    done = subprocess.run([sys.executable, '-I', '-c', PASS, str(tools), str(home)], capture_output=True, text=True,
                          errors='replace')
    return done.stdout + done.stderr


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    for number, line in enumerate(sys.stdin):
        print(answer(root, case / str(number), line), flush=True)


if __name__ == '__main__':
    main()

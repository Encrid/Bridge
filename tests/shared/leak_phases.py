# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import os
import subprocess
import sys
from pathlib import Path

# Runs the leaks pass of test.py with each phase made empty, and prints what the pass says.
# The row cut names the last phase in C23_PHASES_CUT, so the pass does not say it.
# The row outside does it with no C23_TEST, as a run outside test.py, so the pass refuses it.
# The row stops has a report that stops the run, and the pass still says the time of the report.
PASS = '''
import argparse
import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
import build, fail, leaks, rewrite, shared, test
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
def stopped(*given):
    shared.die('cases that do not give back what they take: 1; exemptions that are faults: 0')
leaks.reported = stopped if sys.argv[3] == 'stops' else (lambda *given: None)
test.tallied(argparse.Namespace(broken=False, toolchain=False, copies=None, rounds=None, branches=False, part=None,
                                group=None, k=None))
'''


def answer(root, home, line):
    home.mkdir(parents=True, exist_ok=True)
    words = line.split()
    env = {name: value for name, value in os.environ.items() if name != 'C23_PHASES_CUT'}
    if 'cut' in words or 'outside' in words:
        env['C23_PHASES_CUT'] = 'the report'
    if 'outside' in words:
        env.pop('C23_TEST', None)
    tools = root / '.toolchain' / 'tools'
    done = subprocess.run([sys.executable, '-I', '-c', PASS, str(tools), str(home),
                           'stops' if 'stops' in words else 'goes'], capture_output=True, text=True,
                          errors='replace', env=env)
    return done.stdout + done.stderr


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    for number, line in enumerate(sys.stdin):
        print(answer(root, case / str(number), line), flush=True)


if __name__ == '__main__':
    main()

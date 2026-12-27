# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import contextlib
import hashlib
import io
import random
import shutil
import sys
import types
from pathlib import Path

import libraries
import runs
import scans
import shipped
import timed

# Runs the rules of the parts in Python: timed, libraries, shipped, runs and scans. Each rule draws its inputs from a
# seed, runs the tool, and compares what it says with a model. Each line of the input names a rule, or a rule and a cut
# of it. A cut changes a text of the tool before the run, and stops at its first fault. A rule fails too if no input
# reached a kind that it names.
RULES = {**timed.RULES, **libraries.RULES, **shipped.RULES, **runs.RULES, **scans.RULES}


class Lost(Exception):
    pass


def loaded(root, tool, changes):
    # A rule of 2 tools gets the first one, and beside in it is the second one.
    texts = {root / one: (root / one).read_text(encoding='utf-8') for one in tool.split()}
    for old, new in changes:
        count = sum(text.count(old) for text in texts.values())
        if count != 1:
            raise Lost('%s holds %d times the text of a cut: %s' % (tool, count, old))
        texts = {path: text.replace(old, new) for path, text in texts.items()}
    made = []
    for path, text in texts.items():
        made.append(types.ModuleType(path.stem))
        made[-1].__file__ = str(path)
        exec(compile(text, str(path), 'exec'), made[-1].__dict__)
    made[0].beside = made[-1]
    return made[0]


def told_by(run, args):
    said, sys.argv = io.StringIO(), [Path(run.__code__.co_filename).name, *args]
    with contextlib.redirect_stdout(said):
        try:
            run()
        except SystemExit as stop:
            print('status 1: %s' % stop)
        except Exception as fault:
            print('raises', type(fault).__name__)
    return said.getvalue().splitlines()


def drawn(draws, seeds, count):
    every, digests = [], []
    for seed in seeds:
        draw = random.Random(seed)
        mine = [draws(draw) for _ in range(count)]
        digests.append(hashlib.sha256(repr(mine).encode()).hexdigest()[:16])
        every += [(seed, at, one) for at, one in enumerate(mine)]
    return every, digests


def ran(root, folder, seeds, words, made):
    tool, draws, judge, count, kinds, cuts = RULES[words[0]]
    module = loaded(root, tool, cuts[' '.join(words[1:])] if words[1:] else ())
    if words[0] not in made:
        made[words[0]] = drawn(draws, seeds, count)
    (every, digests), reach, faults = made[words[0]], dict.fromkeys(kinds, 0), []
    for seed, at, one in every:
        here = folder / ('%d-%d' % (seed, at))
        here.mkdir(parents=True)
        faults += ['seed %d: input %d: %s' % (seed, at, fault) for fault in judge(module, told_by, here, one, reach)]
        shutil.rmtree(here)
        if faults and words[1:]:
            return faults, reach, digests
    missed = [kind for kind, times in reach.items() if not times and not words[1:]]
    return faults + ['no input reached: ' + kind for kind in missed], reach, digests


def main():
    root, folder = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    seeds = [int(one) for one in Path(sys.argv[3]).read_text(encoding='utf-8').split()]
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    timed.MACHINE[:] = sys.argv[4:6]
    shipped.prepared(root, sys.argv[4])
    if len(sys.argv) > 6:
        scans.prepared(root, sys.argv[6])
    made = {}
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1))
        # A cut that is lost has no fault, so its false variant passes, and --break tells it.
        try:
            faults, reach, digests = ran(root, folder / ('row%d' % number), seeds, line.split(), made)
        except Lost as lost:
            faults, reach, digests = [], lost, []
        print('\n'.join(faults[:3] + ['the reach: %s' % reach, 'inputs: ' + ' '.join(digests)]))
        print('the rule %s: %d fail' % (line.split()[0], len(faults)))
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()

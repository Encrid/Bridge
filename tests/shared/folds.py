# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import hashlib
import random
import sys
from pathlib import Path

# The rule of the worlds of a table with --break. Each seed draws tables: rows with a true input of a small pool, so
# rows share it, and rows whose false input disturbs each later row of the run that has 1 true input. The run is a
# stub: it gives the verdicts that a program with that state gives. The rule: a table fails if a row disturbs the true
# input of another row, wherever the 2 rows stand in the table. The verdict then names a row that disturbs. A table
# with no such row passes. Each world runs each true input 1 time at most.
# Each line of the input names a mode. kept runs test.py as it is. behind gives the true rows of a world first, and
# twins runs each true row, as it did.
WAYS = 'the row "'


def drawn(draw):
    rows = []
    for at in range(draw.randint(2, 9)):
        given = 'input %d' % draw.randrange(4)
        rows.append({'name': 'row %d' % at, 'in': given, 'claims': {'line': [given]},
                     'false': 'input %d' % draw.randrange(4) if draw.random() < 0.3 else 'none'})
    return rows


def run_of(worst):
    def raced(config, values, outputs, group, where, case, broken, count, counted, failing, order):
        held, found, seen = set(), [None] * len(case['rows']), []
        for at in order:
            row = case['rows'][at]
            if at in broken:
                held.add(row['false'])
                found[at] = (True, 'fails, as it must')
            else:
                seen.append(row['in'])
                found[at] = (False, 'differs') if row['in'] in held else (True, 'as written')
        worst.append(max([seen.count(one) for one in seen], default=0))
        return found, [(0, '')], []
    return raced


def table_faults(test, rows, name, reach):
    worst = []
    test.raced = run_of(worst)
    test.GIVEN['masks'] = 'all'
    found, _ = test.masked({}, {}, {}, 'g', 'g/0', {'rows': rows}, 1, False, None)
    pairs = [(at, one) for at, row in enumerate(rows) for one, other in enumerate(rows)
             if at != one and row['false'] == other['in']]
    reach['disturbed'] += bool(pairs)
    reach['in front'] += any(one < at for at, one in pairs) and not any(one > at for at, one in pairs)
    reach['quiet'] += not pairs
    reach['shared'] += len({row['in'] for row in rows}) < len(rows)
    wrong = [how for ok, how in found if not ok]
    named = {how.split(WAYS)[1].split('"')[0] for how in wrong if WAYS in how}
    faults = []
    if bool(wrong) != bool(pairs):
        faults.append('%s: %d rows fail, and %d pairs of rows disturb' % (name, len(wrong), len(pairs)))
    if len(named - {rows[at]['name'] for at, _ in pairs}) or (pairs and not named):
        faults.append('%s: the verdicts name %s' % (name, sorted(named)))
    if max(worst) > 1:
        faults.append('%s: a world runs 1 true input %d times' % (name, max(worst)))
    return faults


def cut(test, mode):
    folded = test.folded
    if mode == 'behind':
        def turned(run, rows, flipped):
            def last(mine, false):
                order = [at for at in range(len(mine)) if at not in false] + sorted(false)
                found, ends, tail = run([mine[at] for at in order], frozenset(order.index(at) for at in false))
                return [found[order.index(at)] for at in range(len(mine))], ends, tail
            return folded(last, rows, flipped)
        test.folded = turned
    if mode == 'twins':
        test.twins_of = lambda rows, flipped: list(range(len(rows)))


def main():
    root, seeds = Path(sys.argv[1]), [int(one) for one in Path(sys.argv[2]).read_text(encoding='utf-8').split()]
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import test
    kept = test.folded, test.twins_of
    for number, line in enumerate(sys.stdin):
        test.folded, test.twins_of = kept
        cut(test, line.strip())
        reach, faults, digests = dict.fromkeys(('disturbed', 'in front', 'quiet', 'shared'), 0), [], []
        for seed in seeds:
            draw = random.Random(seed)
            tables = [drawn(draw) for _ in range(40)]
            digests.append(hashlib.sha256(repr(tables).encode()).hexdigest()[:16])
            for at, rows in enumerate(tables):
                faults += table_faults(test, rows, 'seed %d: table %d' % (seed, at), reach)
        print('row %d:' % (number + 1))
        print('\n'.join(faults[:3] + ['the reach: %s' % reach, 'inputs: ' + ' '.join(digests)]))
        missed = sum(not count for count in reach.values())
        print('the rule of the worlds: %d fail' % (len(faults) + missed if line.strip() == 'kept' or not missed else 0))
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()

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
# verdicts is the rule of the verdict of 1 run. Each seed draws a status, lines of output and a claim. A false variant
# is proven only if its claim is false, no line names a refusal, and the command wrote something or ended with 0, or
# with the crash that the variant states. Thus a program that is not there proves nothing. silent hides from judged
# that a command wrote nothing.
WAYS = 'the row "'
CRASH = 0xC00000FD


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
    if mode == 'silent':
        judged = test.judged
        test.judged = lambda config, group, broken, run: judged(
            config, group, broken, ([(code, said or 'no line') for code, said in run[0]], *run[1:]))


def drawn_run(draw):
    lines = [draw.choice(('the claim', 'another line', 'REFUSED at 3')) for _ in range(draw.choice((0, 0, 1, 2)))]
    claims = {'line': ['the claim']} if draw.random() < 0.7 else {}
    claims.update({} if claims and draw.random() < 0.5 else {'status': 0})
    crash = draw.random() < 0.2
    return CRASH if crash else draw.choice((0, 0, 1, 2)), lines, claims


def verdict_faults(test, given, name, reach):
    code, lines, claims = given
    config, mine = {'test': {'refusal': 'REFUSED', 'timeout': 1}}, {
        test.WROTE: [], test.RAN: ['a program'], test.CRASHES: code == CRASH, test.MEANT: []}
    held = claims.get('status', code) == code and all(one in lines for one in claims.get('line', []))
    clean, silent = 'REFUSED at 3' not in lines, bool(code) and not lines and code != CRASH
    reach['a stated crash'] += code == CRASH and not lines
    reach['a silent end'] += silent and not held
    reach['a refusal'] += not clean and not held
    reach['a proof'] += clean and not silent and not held
    reach['a true claim'] += clean and held
    faults = []
    runs = ((True, clean and not silent and not held), (False, held and clean))
    for broken, want in runs[:1] if code == CRASH else runs:
        ok, how, _ = test.judged(config, 'g', broken, ([(code, '\n'.join(lines))], [claims], mine))
        if ok != want:
            faults.append('%s: status %d, %s, %s: %s' % (name, code, lines, 'false' if broken else 'true', how))
    return faults


RULES = {'worlds': (drawn, table_faults, ('disturbed', 'in front', 'quiet', 'shared')),
         'verdicts': (drawn_run, verdict_faults, ('a silent end', 'a refusal', 'a stated crash', 'a proof', 'a true claim'))}


def main():
    root, seeds = Path(sys.argv[1]), [int(one) for one in Path(sys.argv[2]).read_text(encoding='utf-8').split()]
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import test
    kept = test.folded, test.twins_of, test.judged
    for number, line in enumerate(sys.stdin):
        test.folded, test.twins_of, test.judged = kept
        mode = line.strip()
        cut(test, mode)
        rule = 'verdicts' if mode in ('verdicts', 'silent') else 'worlds'
        draws, judge, kinds = RULES[rule]
        reach, faults, digests = dict.fromkeys(kinds, 0), [], []
        for seed in seeds:
            draw = random.Random(seed)
            tables = [draws(draw) for _ in range(200 if rule == 'verdicts' else 40)]
            digests.append(hashlib.sha256(repr(tables).encode()).hexdigest()[:16])
            for at, one in enumerate(tables):
                faults += judge(test, one, 'seed %d: input %d' % (seed, at), reach)
        print('row %d:' % (number + 1))
        print('\n'.join(faults[:3] + ['the reach: %s' % reach, 'inputs: ' + ' '.join(digests)]))
        missed = sum(not count for count in reach.values())
        whole = mode in ('kept', 'verdicts') or not missed
        print('the rule of the %s: %d fail' % (rule, len(faults) + missed if whole else 0))
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()

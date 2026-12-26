# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import functools
import hashlib
import json
import os
import random
import re
import subprocess
import sys
from pathlib import Path

# The rule of the jobs of ci.yml. Each seed draws runs of a pull request: the branch that it goes into, the end of
# each step of each job, a scope with no group, a job that GitHub cancels or never starts, and a gate whose step does
# not start. A run has no fault, 1 fault, or many. The program reads the jobs, the conditions and the shell text of ci.yml, evaluates each condition, and
# runs each shell text with the bash of git. The rule: a job check passes only if each gate of each target ran and
# passed, and it passes then. A check that GitHub skips counts as green for a required check, so it counts so here.
# Each other line of the input cuts 1 part of ci.yml: the step Ran, the condition always(), or the test of the result.
ENDS = ('success', 'failure', 'cancelled')
TARGETS = 5
RAN = '        if: %s\n        env:\n          SCOPE'
CUTS = {'ran': (RAN % '${{ !cancelled() }}', RAN % 'false'),
        'always': ('    if: always()\n', ''),
        'result': ('test "$RESULT" = success', 'test "$RESULT" != failure')}


@functools.cache
def block(text, name, indent):
    found = re.search(r'^%s%s:\n((?:%s +.*\n|\n)+)' % (indent, name, indent), text, re.M)
    return found[1]


@functools.cache
def steps_of(job):
    steps = {}
    for part in re.split(r'^      - ', job.partition('    steps:\n')[2], flags=re.M)[1:]:
        name = re.match(r'name: (.*)\n', part)
        if name:
            when = re.search(r'^        if: (.*)$', part, re.M)
            env = dict(re.findall(r'^          (\w+): \$\{\{ (.*) \}\}$', part, re.M))
            run = re.search(r'^        run: (?:\|\n((?:          .*\n?|\n)+)|(.*))', part, re.M)
            steps[name[1]] = {'if': when[1] if when else 'success()', 'env': env,
                              'run': re.sub(r'^          ', '', run[1] or run[2], flags=re.M)}
    return steps


@functools.cache
def translated(text):
    text = re.sub(r'^\$\{\{ (.*) \}\}$', r'\1', text)
    words = re.findall(r"'[^']*'|&&|\|\||==|!=|!|[(),]|[\w.-]+", text)
    names = {'&&': 'and', '||': 'or', '!': 'not', '==': '==', '!=': '!=', '(': '(', ')': ')', ',': ','}
    calls = ('contains', 'fromJSON', 'always', 'cancelled', 'success', 'false')
    return compile(' '.join(names.get(word) or (word if word[0] == "'" or word in calls else 'known.get(%r, "")' % word)
                            for word in words), text, 'eval')


def value_of(text, known):
    return eval(translated(text), {
        'known': known, 'contains': lambda whole, part: part in whole, 'fromJSON': json.loads, 'false': False,
        'always': lambda: True, 'cancelled': lambda: known['cancelled'], 'success': lambda: known['success']})


def bash():
    if os.name != 'nt':
        return 'bash'
    done = subprocess.run(['git', '--exec-path'], capture_output=True, text=True, check=True)
    return str(Path(done.stdout.strip()).parents[2] / 'bin' / 'bash.exe')


def passes(text, env, kept, shell=[None]):
    key = text, tuple(sorted(env.items()))
    if key not in kept:
        shell[0] = shell[0] or bash()
        kept[key] = subprocess.run([shell[0], '--noprofile', '--norc', '-eo', 'pipefail', '-c', text],
                                   env=dict(os.environ, **env), capture_output=True).returncode == 0
    return kept[key]


def job_end(steps, gate, into, drawn, kept):
    known = {'matrix.gates': gate, 'github.base_ref': into, 'env.INTO': into, 'cancelled': False, 'success': True,
             'steps.fetch.outcome': drawn['fetch'], 'steps.scope.outcome': 'skipped',
             'steps.scope.outputs.groups': '', 'steps.scope.outputs.gates': ''}
    known['success'] = drawn['fetch'] == 'success'
    ran = False
    for name in ('Scope', 'Test', 'Break', 'Branches', 'Leaks', 'Ran'):
        step, end = steps[name], drawn['scope'] if name == 'Scope' else drawn['gate']
        if name == drawn['lost'] or not value_of(step['if'], known):
            end = 'skipped'
        elif name == 'Ran':
            env = {one: str(value_of(text, known)) for one, text in step['env'].items()}
            end = 'success' if passes(step['run'], env, kept) else 'failure'
        elif name == 'Scope' and end == 'success' and drawn['groups']:
            known.update({'steps.scope.outputs.groups': 'a b', 'steps.scope.outputs.gates': gate})
        elif name.lower() == gate:
            ran = end == 'success'
        known['steps.%s.outcome' % name.lower()] = end
        known['success'] &= end not in ('failure', 'cancelled')
        known['cancelled'] |= end == 'cancelled'
    whole = ran or (drawn['fetch'] == drawn['scope'] == 'success' and not drawn['groups'])
    return ('cancelled' if known['cancelled'] else 'success' if known['success'] else 'failure'), whole


def drawn_job(draw, name, groups, only=None):
    # only names the 1 fault of a run with 1 fault. With no name, each fault comes 1 time in 10.
    def end(part, *others):
        return draw.choice(others) if only == part or (only is None and draw.random() < 0.1) else 'success'
    return {'fetch': end('fetch', 'failure'), 'scope': end('scope', 'failure'), 'groups': groups,
            'gate': end('gate', 'failure', 'cancelled'), 'whole': end('whole', 'cancelled', 'skipped'),
            'lost': None if end('lost', '') else name.capitalize()}


def run_faults(text, draw, kept, reach):
    into = draw.choice(('dev', 'main', 'main'))
    gate, check = block(text, 'gate', '  '), block(text, 'check', '  ')
    gates = value_of(re.search(r'^        gates: (.*)$', gate, re.M)[1], {'github.base_ref': into})
    groups, faults, names = draw.random() < 0.9, draw.choice(('none', 'one', 'one', 'many')), gates * TARGETS
    alone, part = draw.randrange(len(names)), draw.choice(('fetch', 'scope', 'gate', 'whole', 'lost'))
    jobs = [(name, drawn_job(draw, name, groups, None if faults == 'many' else
                             part if faults == 'one' and at == alone else 'none')) for at, name in enumerate(names)]
    ends = [(drawn['whole'], False) if drawn['whole'] != 'success' else
            job_end(steps_of(gate), name, into, drawn, kept) for name, drawn in jobs]
    result = next((end for end in ('failure', 'cancelled', 'skipped') if end in [one for one, _ in ends]), 'success')
    when = re.search(r'^    if: (.*)$', check, re.M)
    known = {'needs.gate.result': result, 'success': result == 'success', 'cancelled': False}
    step = steps_of(check)['Gates']
    env = {one: str(value_of(value, known)) for one, value in step['env'].items()}
    green = passes(step['run'], env, kept) if value_of(when[1] if when else 'success()', known) else True
    want = all(whole for _, whole in ends)
    reach['green' if want else 'red'] += 1
    reach[result] += 1
    reach['a gate that did not run'] += any(drawn['lost'] is not None for _, drawn in jobs)
    faults = [] if green == want else ['into %s: check is %s, and the gates end with %s'
                                       % (into, 'green' if green else 'red', result)]
    if set(gates) != ({'test', 'break', 'branches', 'leaks'} if into == 'main' else {'test'}):
        faults.append('into %s: the gates are %s' % (into, gates))
    return faults, repr((into, jobs))


def main():
    root, seeds = Path(sys.argv[1]), [int(one) for one in Path(sys.argv[2]).read_text(encoding='utf-8').split()]
    written, kept = (root / '.github/workflows/ci.yml').read_text(encoding='utf-8'), {}
    for number, line in enumerate(sys.stdin):
        text, mode = written, line.strip()
        if mode != 'kept':
            assert text.count(CUTS[mode][0]) == 1, mode
            text = text.replace(*CUTS[mode])
        reach = dict.fromkeys(('green', 'red') + ENDS + ('skipped', 'a gate that did not run'), 0)
        faults, digests = [], []
        for seed in seeds:
            draw = random.Random(seed)
            made = [run_faults(text, draw, kept, reach) for _ in range(150)]
            faults += ['seed %d: %s' % (seed, fault) for found, _ in made for fault in found]
            digests.append(hashlib.sha256(repr([one for _, one in made]).encode()).hexdigest()[:16])
        print('row %d:' % (number + 1))
        print('\n'.join(faults[:3] + ['the reach: %s' % reach, 'inputs: ' + ' '.join(digests)]))
        missed = sum(not count for count in reach.values()) if mode == 'kept' else 0
        print('the rule of the jobs: %d fail' % (len(faults) + missed))
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()

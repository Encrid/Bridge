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
# not start. A run has no fault, 1 fault, or many. The program reads the jobs, the conditions and the shell text of
# ci.yml, evaluates each condition, and runs each shell text with the bash of git. The rule: a job check passes only if
# each gate of each target ran and passed, and it passes then. A check that GitHub skips counts as green for a required
# check, so it counts so here.
# A seed draws the event too. A new base starts the gates again. A new title or text starts no job: GitHub then makes no
# check with a name of a target, so the checks of the last run stay, and that run goes on.
# Each other line of the input cuts 1 part of ci.yml.
# GitHub starts no job of a file that is no YAML, and this rule reads it by its lines. So a value with no quotes must have
# no colon before a space.
# A pull request into main runs the 4 gates on each target. Any other one runs test there, and leaks on 1 target.
ENDS = ('success', 'failure', 'cancelled')
TARGETS = ('x86_64-linux-gnu', 'aarch64-linux-gnu', 'x86_64-windows-gnu', 'aarch64-windows-gnu')
GATES = ('test', 'break', 'branches', 'leaks')
FEWER = [('test', target) for target in TARGETS] + [('leaks', 'aarch64-linux-gnu')]
RAN = '        if: %s\n        env:\n          SCOPE'
EVENTS = ('opened', 'synchronize', 'reopened', 'a new base', 'a new text')
CUTS = {'events': (', edited]', ']'),
        'text': (' || github.event.changes.base.ref.from)\n', ' || true)\n'),
        'base': ("    if: github.event.action != 'edited' || github.event.changes.base.ref.from\n",
                 "    if: github.event.action != 'edited'\n"),
        'group': ("'gates' || github.run_id", "'gates' || 'gates'"),
        'left': ('"break", "branches", "leaks"]', '"break", "branches"]'),
        'fewer': ("'[\"test\", \"leaks\"]'", "'[\"test\"]'"),
        'excluded': ("'main' && '[]'", "'main' && '[{\"gates\":\"break\"}]'"),
        'more': ('{"target":"x86_64-windows-gnu", "gates":"leaks"}, ', ''),
        'spaced': ('{"target":"aarch64-windows-gnu"', '{"target": "aarch64-windows-gnu"'),
        'ran': (RAN % '${{ !cancelled() }}', RAN % 'false'),
        'always': ('    if: always() && ', '    if: '),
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
    calls = ('contains', 'fromJSON', 'always', 'cancelled', 'success', 'false', 'true')
    return compile(' '.join(names.get(word) or (word if word[0] == "'" or word in calls else 'known.get(%r, "")' % word)
                            for word in words), text, 'eval')


# GitHub adds success() to a condition of a job that names no function of the status.
def starts(job, known):
    when = re.search(r'^    if: (.*)$', job, re.M)
    text = when[1] if when else 'true'
    return bool(value_of(text if re.search(r'(always|cancelled|success|failure)\(', text) else 'success() && (%s)' % text,
                         known))


def value_of(text, known):
    return eval(translated(text), {
        'known': known, 'contains': lambda whole, part: part in whole, 'fromJSON': json.loads, 'false': False, 'true': True,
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


def group_of(text, known):
    return re.sub(r'\$\{\{ (.*?) \}\}', lambda part: str(value_of(part[1], known)),
                  re.search(r'^  group: (.*)$', text, re.M)[1])


def event_of(text, draw, gate, check, reach):
    event = draw.choice(EVENTS + EVENTS[3:])
    known = {'github.event.action': event if event in EVENTS[:3] else 'edited', 'github.ref': 'refs/pull/7/merge',
             'github.run_id': str(draw.randrange(10 ** 9)), 'github.workflow': 'ci', 'success': True, 'cancelled': False,
             'github.event.changes.base.ref.from': 'dev' if event == 'a new base' else ''}
    reach[event] += 1
    types = re.search(r'^    types: \[(.*)\]$', text, re.M)[1].split(', ')
    faults = [] if known['github.event.action'] in types else ['%s starts no run' % event]
    runs, last = event != 'a new text', group_of(text, {**known, 'github.event.action': 'opened'})
    after = {**known, 'success': runs}
    if (starts(gate, known), starts(check, after)) != (runs, runs) and not faults:
        faults.append('%s: the gates %s' % (event, 'do not run' if runs else 'or their checks run'))
    if (group_of(text, known) == last) != runs:
        faults.append('%s %s the run before it' % (event, 'does not stop' if runs else 'stops'))
    return known, faults, runs and not faults


# The jobs of the matrix: each gate of each target, less each one that a row of exclude names by all its keys.
def jobs_of(gate, known):
    targets = re.search(r'^        target: \[(.*)\]$', gate, re.M)[1].split(', ')
    gates, less = (value_of(re.search(r'^        %s: (.*)$' % key, gate, re.M)[1], known) for key in ('gates', 'exclude'))
    every = [{'gates': one, 'target': target} for target in targets for one in gates]
    return [(job['gates'], job['target']) for job in every if not any(row.items() <= job.items() for row in less)]


def run_faults(text, draw, kept, reach):
    into = draw.choice(('dev', 'main', 'main'))
    gate, check = block(text, 'gate', '  '), block(text, 'check', '  ')
    event, faults, runs = event_of(text, draw, gate, check, reach)
    if not runs:
        return faults, repr(event)
    made = jobs_of(gate, {'github.base_ref': into})
    groups, faults, names = draw.random() < 0.9, draw.choice(('none', 'one', 'one', 'many')), [name for name, _ in made]
    alone, part = draw.randrange(len(names)), draw.choice(('fetch', 'scope', 'gate', 'whole', 'lost'))
    jobs = [(name, drawn_job(draw, name, groups, None if faults == 'many' else
                             part if faults == 'one' and at == alone else 'none')) for at, name in enumerate(names)]
    ends = [(drawn['whole'], False) if drawn['whole'] != 'success' else
            job_end(steps_of(gate), name, into, drawn, kept) for name, drawn in jobs]
    result = next((end for end in ('failure', 'cancelled', 'skipped') if end in [one for one, _ in ends]), 'success')
    known = {**event, 'needs.gate.result': result, 'success': result == 'success', 'cancelled': False}
    step = steps_of(check)['Gates']
    env = {one: str(value_of(value, known)) for one, value in step['env'].items()}
    green = passes(step['run'], env, kept) if starts(check, known) else True
    want = all(whole for _, whole in ends)
    reach['green' if want else 'red'] += 1
    reach[result] += 1
    reach['a gate that did not run'] += any(drawn['lost'] is not None for _, drawn in jobs)
    faults = [] if green == want else ['into %s: check is %s, and the gates end with %s'
                                       % (into, 'green' if green else 'red', result)]
    if sorted(made) != sorted([(name, target) for name in GATES for target in TARGETS] if into == 'main' else FEWER):
        faults.append('into %s: the jobs are %s' % (into, made))
    return faults, repr((event, into, jobs))


def value_faults(text):
    faults, block = [], None
    for number, line in enumerate(text.split('\n'), 1):
        depth, pair = len(line) - len(line.lstrip()), re.match(r'\s*(?:- )*[\w.-]+: (.*)$', line)
        if block is not None and (depth > block or not line.strip()):
            continue
        block = depth if pair and re.fullmatch(r'[|>][+-]?', pair[1]) else None
        if pair and pair[1][:1] not in tuple('\'"[{|>') and ': ' in pair[1]:
            faults.append('line %d is no YAML: a value with no quotes has a colon and a space' % number)
    return faults


def main():
    root, seeds = Path(sys.argv[1]), [int(one) for one in Path(sys.argv[2]).read_text(encoding='utf-8').split()]
    written, kept = (root / '.github/workflows/ci.yml').read_text(encoding='utf-8'), {}
    for number, line in enumerate(sys.stdin):
        text, mode = written, line.strip()
        if mode != 'kept':
            assert text.count(CUTS[mode][0]) == 1, mode
            text = text.replace(*CUTS[mode])
        reach = dict.fromkeys(('green', 'red') + EVENTS + ENDS + ('skipped', 'a gate that did not run'), 0)
        faults, digests = value_faults(text), []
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

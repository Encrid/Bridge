# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""Claims that the rule of the refused calls has a trial for each call of the headers and each refusal of the docs."""
import re
import subprocess
import sys
import tomllib
from pathlib import Path

TRIAL = re.compile(r'^refused: (\S+) of ([^:]+): (.*)$')
PART = re.compile(r'(<[^>]+>)')


def calls_of(root):
    """Gives each function of the host and each entry of a module, from the 2 headers."""
    host = (root / 'include/bridge.h').read_text(encoding='utf-8')
    entries = (root / 'include/bridge_abi.h').read_text(encoding='utf-8')
    return (re.findall(r'^BRIDGE_API[^;(]*?\b(bridge_\w+)\(', host, re.M)
            + re.findall(r'^    \w+ \(\*(\w+)\)\(', entries, re.M))


def refusals_of(root, doc):
    """Gives the texts of each heading under the messages of a document."""
    text = (root / doc).read_text(encoding='utf-8').split('\n## Messages\n', 1)[1].split('\n## ', 1)[0]
    parts = re.split(r'^### (.*)$', text, flags=re.M)
    return {(doc, name): re.findall(r'^- `(.*)`$', body, re.M) for name, body in zip(parts[1::2], parts[2::2])}


def is_said(refusal, texts):
    """Tells whether a trial said the refusal, with any text for each part that changes."""
    wanted = re.compile(''.join('.+' if PART.fullmatch(part) else re.escape(part) for part in PART.split(refusal)))
    return any(wanted.search(text) for text in texts)


def faults_of_calls(calls, trials, stated):
    """Says each call with no trial that is not stated to change nothing, and each statement that is old."""
    tried = {call for _, of, _ in trials for call in of.split()}
    for call in calls:
        if call not in tried and call not in stated:
            yield 'the call %s has no trial' % call
    for call in stated:
        if call in tried or call not in calls:
            yield 'the call %s has a trial or is no call, and the list states it' % call


def faults_of_heading(key, refusals, group, trials):
    """Says a heading whose count of refusals is not the stated one, in all or without those that a trial says."""
    names = {name for name, _, _ in trials}
    texts = [text for _, _, text in trials]
    left = [text for text in refusals if 'rest' not in group or not is_said(text, texts)]
    stated = group.get('rest', group.get('count'))
    if len(left) != stated:
        yield '%s, %s: %d refusals share a trial, and the list states %d:' % (*key, len(left), stated)
        yield from left
    if stated and group.get('trial') not in names and 'why' not in group:
        yield '%s, %s: there is no trial %s, and no reason' % (*key, group.get('trial'))


def main():
    """Runs 1 seed of the rule. A word after the program names 1 trial, so each other call has none."""
    root, program = Path(sys.argv[1]), sys.argv[2]
    run = subprocess.run([program, 'refused', '--seeds', '1', *sys.argv[3:]], capture_output=True, text=True,
                         encoding='utf-8', errors='replace', check=False)
    trials = [found.groups() for line in run.stdout.splitlines() for found in [TRIAL.match(line)] if found]
    stated = tomllib.loads((root / 'tests/shared/refusals.toml').read_text(encoding='utf-8'))
    groups = {(group['doc'], group['heading']): group for group in stated['group']}
    found = {key: texts for doc in sorted({doc for doc, _ in groups}) for key, texts in refusals_of(root, doc).items()}
    faults = list(faults_of_calls(calls_of(root), trials, [name for row in stated['reads'] for name in row['calls']]))
    faults += ['%s, %s: the list does not state this heading' % key for key in found if key not in groups]
    faults += ['%s, %s: the document has no such heading' % key for key in groups if key not in found]
    for key, texts in found.items():
        faults += faults_of_heading(key, texts, groups[key], trials) if key in groups else []
    faults += ['the rule failed'] if run.returncode else []
    for fault in faults:
        print('refusals.py: %s' % fault)
    print('refusals.py: %d trials, %d faults' % (len(trials), len(faults)))
    return 1 if faults else 0


if __name__ == '__main__':
    sys.exit(main())

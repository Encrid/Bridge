# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import re
import sys
import tomllib
from pathlib import Path

GROUPS = ('config.toml', 'rules.toml', 'seam.toml', 'storage.toml')


def listed(root):
    """Gives the name of each cut, X(name), in the lists of src/bridge/bridge_cuts.def."""
    text = (root / 'src/bridge/bridge_cuts.def').read_text(encoding='utf-8')
    return [name for line in text.splitlines() if line.startswith('#define BRIDGE_CUTS_')
            for name in re.findall(r'\bX\((\w+)\)', line.split(')', 1)[1])]


def tabled(root):
    """Gives the cut of each entry of the table of the rule cuts, which runs each one."""
    text = (root / 'tests/rules/rules_cuts_table.c').read_text(encoding='utf-8')
    return re.findall(r'^    \{ "(\w+)",', text, re.M)


def selected(root):
    """Gives the cut of each false row and each fault of a list, --cut <name> or cut <name>, but not of a row that claims a refused name."""
    cases = [case for group in GROUPS for case in tomllib.loads(
        (root / 'tests/shared/cases' / group).read_text(encoding='utf-8'))['case']]
    falses = [case['false'] for case in cases if 'false' in case]
    alone = [' '.join(false.get('run', [])) for one in falses for false in (one if isinstance(one, list) else [one])]
    texts = [row['false'] for case in cases for row in case.get('rows', [])
             if not any('no cut' in line for line in row['claims'].get('line', []))]
    return [found.group(1) for text in alone + texts for found in [re.search(r' (?:--)?cut (\w+)', text)] if found]


def main():
    """Says each cut that no run selects, and each selected name that is no cut. More names come as words."""
    root = Path(sys.argv[1])
    cuts = listed(root) + sys.argv[2:]
    picks = tabled(root) + selected(root)
    faults = ['the cut %s is selected by no run' % name for name in cuts if name not in picks]
    faults += ['a run selects %s, which is no cut' % name for name in picks if name not in cuts + ['none']]
    for fault in faults:
        print('cut_names.py: %s' % fault)
    print('cut_names.py: %d cuts, %d runs, %d faults' % (len(cuts), len(picks), len(faults)))
    return 1 if faults else 0


if __name__ == '__main__':
    sys.exit(main())

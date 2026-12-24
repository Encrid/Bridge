# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""Claims that the rule stray tries each call of the headers that takes the id of an entity."""
import re
import subprocess
import sys
from pathlib import Path

ID = re.compile(r'\buint64_t (\w*id|target|source|holder|entity);|\buint32_t from;')
STRUCT = re.compile(r'typedef struct \{([^}]*)\} (bridge_\w+_t);')
GIVEN = re.compile(r'\buint64_t id\b|const uint64_t \*ids\b')
AT = {
    'declare': 'declaration', 'add_system': 'system_statement', 'observe': 'observer_statement',
    'describe': 'lookup', 'find': 'lookup', 'holders': 'holders', 'clone': 'clone', 'resize': 'resize',
}


def takes_id(given, types):
    """Tells whether a parameter gives an id, alone or in a struct that the call only reads."""
    if GIVEN.search(given):
        return True
    return any(re.search(r'(const %s \*|\b%s \w+$)' % (name, name), given.strip()) for name in types)


def struct_at(name, given, known):
    """Gives the struct at the place that an entry gets, or an empty text. An unknown one is a fault."""
    if 'uint32_t at' not in given:
        return ''
    struct = 'bridge_%s_t' % AT.get(name, '')
    if struct not in known:
        sys.exit('stray_calls.py: no struct is known for the place that the entry %s gets' % name)
    return struct


def calls_with_ids(root):
    """Gives each function of the host and each entry of a module that takes an id, from the 2 headers."""
    host = (root / 'include/bridge.h').read_text(encoding='utf-8')
    entries = (root / 'include/bridge_abi.h').read_text(encoding='utf-8')
    structs = STRUCT.findall(host + entries)
    known = {name for _, name in structs}
    types = [name for body, name in structs if ID.search(body)]
    calls = re.findall(r'^BRIDGE_API[^;(]*?\b(bridge_\w+)\(([^;]*)\);', host, re.M)
    calls += re.findall(r'^    \w+ \(\*(\w+)\)\(([^;]*)\);', entries, re.M)
    return {name for name, given in calls
            if struct_at(name, given, known) in types or any(takes_id(part, types) for part in given.split(','))}


def main():
    """Runs 1 seed of the rule. A word after the program is a call that the headers seem to have too."""
    root, program = Path(sys.argv[1]), sys.argv[2]
    run = subprocess.run([program, 'stray', '--seeds', '1'], capture_output=True, text=True, encoding='utf-8',
                         errors='replace', check=False)
    tried = {name for line in run.stdout.splitlines() if line.startswith('stray: tried ') for name in line.split()[2:]}
    wanted = calls_with_ids(root) | set(sys.argv[3:])
    for name in sorted(wanted - tried):
        print('stray_calls.py: the call %s takes an id, and the rule does not try it' % name)
    for name in sorted(tried - wanted):
        print('stray_calls.py: the rule tries %s, which takes no id' % name)
    print('stray_calls.py: %d calls take an id' % len(wanted))
    return 1 if wanted != tried or run.returncode else 0


if __name__ == '__main__':
    sys.exit(main())

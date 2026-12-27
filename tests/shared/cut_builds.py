# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import sys
from pathlib import Path

import shared

# No artifact that ships is a cut build or links one. Each test artifact has the flags of the variable aligned, and no
# artifact that ships has one of them. The variable starts each function of a test artifact at a cache line, so that a
# time does not move with the place of the code. tests/shared/shipped.py holds the rule.
ALIGNED = '-falign-functions=64'


def is_cut(artifact):
    return '-cut' in artifact['name'] or 'BRIDGE_TEST_BUILD' in artifact.get('defines', [])


# True if the artifact links a test or a cut artifact of the build. A link whose resolved file lies under the resolved
# out folder names the artifact by its file. A link outside it is not of this build.
def links_test(artifact, named, values):
    out, linked = Path(values['out']).resolve(), []
    for path in artifact.get('link', []):
        file = Path(shared.expanded([path], values)[0]).resolve()
        if not file.is_relative_to(out):
            continue
        name = file.name.split('.')[0]
        if name not in named:
            sys.exit('cut_builds: %s links the file %s of the build output, which names no artifact'
                     % (artifact['name'], file.name))
        linked.append(named[name])
    return any(a.get('test') or is_cut(a) for a in linked)


def faults_of(artifacts, values):
    named, wanted = {a['name']: a for a in artifacts}, set(values['aligned'])
    if ALIGNED not in wanted:
        print('the variable aligned has no ' + ALIGNED)
    for one in artifacts:
        flags = wanted & set(shared.expanded(one.get('flags', []), values))
        if one.get('test') and flags != wanted:
            print('a test artifact with no flags of aligned: ' + one['name'])
        if not one.get('test') and flags:
            print('an artifact of the package with a flag of aligned: ' + one['name'])
        if not one.get('test') and (is_cut(one) or links_test(one, named, values)):
            print('a cut build in the package: ' + one['name'])

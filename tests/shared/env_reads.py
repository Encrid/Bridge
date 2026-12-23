# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import re
import sys
import tomllib
from pathlib import Path

READS = re.compile(r'\b(?:secure_getenv|getenv|_dupenv_s|_wgetenv|GetEnvironmentVariable[AW]?)\s*\(\s*(?:"([^"]*)")?')
ROW_SETS = re.compile(r'"\+env\s+([^=\s"]*)')
PLANTED = {
    'source': ('tests/support/planted.c', 'const char *mode = getenv("HOST_DELTA");\n'),
    'toolchain': ('.toolchain/runtime/planted.h', 'const char *other = getenv("C23_OTHER");\n'),
    'cases': ('tests/shared/cases/planted.toml', '[[case]]\nname = "planted"\nrun = ["planted"]\n'
              'env = { HOST_SWEEP = "1" }\nrows = [\n    { name = "planted", in = "+env HOST_DELTA=1 planted" },\n]\n'),
}


def texts(root, folder, suffixes):
    return [(path.relative_to(root).as_posix(), path.read_text(encoding='utf-8'))
            for path in sorted((root / folder).rglob('*')) if path.suffix in suffixes]


def reads_in(files):
    return [('%s:%d' % (name, number), hit.group(1)) for name, text in files
            for number, line in enumerate(text.splitlines(), 1) for hit in READS.finditer(line)]


def sets_in(files):
    found = [('%s:%d' % (name, number), hit.group(1)) for name, text in files
             for number, line in enumerate(text.splitlines(), 1) for hit in ROW_SETS.finditer(line)]
    for name, text in files:
        data = tomllib.loads(text)
        tables = [(name + ' [test]', data.get('test', {}))] + [
            ('%s case %s' % (name, case.get('name', number)), case) for number, case in enumerate(data.get('case', []))]
        found += [('%s env' % where, key) for where, table in tables for key in table.get('env', {})]
    return found


def scan(root, planted):
    exempt = tomllib.loads((root / 'tests' / 'shared' / 'env_exempt.toml').read_text(encoding='utf-8'))
    allowed = {kind: {one['name']: one['why'] for one in exempt.get(kind, [])} for kind in ('read', 'set')}
    sources = texts(root, 'tests', ('.c', '.h'))
    toolchain = texts(root, '.toolchain/runtime', ('.c', '.h')) + texts(root, '.toolchain/tools', ('.py',))
    cases = texts(root, 'tests/shared/cases', ('.toml',)) + texts(root, '.toolchain', ('.toml',))
    if planted:
        sources.append(PLANTED['source'])
        toolchain.append(PLANTED['toolchain'])
        cases.append(PLANTED['cases'])
    reads = reads_in(sources)
    channels = reads_in(toolchain)
    sets = sets_in(cases)
    stray = [(at, name) for at, name in channels if name not in allowed['read']]
    setting = [(at, name) for at, name in sets if name not in allowed['set']]
    print('scanned %d test sources, %d toolchain files and %d case files' % (len(sources), len(toolchain), len(cases)))
    for at, name in reads:
        print('%s: a test source reads the environment: %s' % (at, name))
    for at, name in stray:
        print('%s: the toolchain reads a variable that is not exempt: %s' % (at, name))
    for at, name in setting:
        print('%s: a case sets a variable that is not exempt: %s' % (at, name))
    for kind, used in (('read', channels), ('set', sets)):
        for name, why in allowed[kind].items():
            print('exempt %s %s: %d times: %s' % (kind, name, sum(1 for _, one in used if one == name), why))
    print('a test source reads the environment: %s' % ('yes' if reads else 'no'))
    print('the toolchain reads a variable that is not exempt: %s' % ('yes' if stray else 'no'))
    print('a case sets a variable that is not exempt: %s' % ('yes' if setting else 'no'))


def main():
    root = Path(sys.argv[1])
    for line in sys.stdin:
        kind, *rest = line.split()
        if kind != 'sources':
            sys.exit('no kind %s' % kind)
        scan(root, bool(rest))
        print('', flush=True)


if __name__ == '__main__':
    main()

# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import re
import subprocess
import sys
import tomllib
from pathlib import Path

C_READS = re.compile(r'\b(?:secure_getenv|_?w?getenv(?:_s)?|_w?dupenv_s|GetEnvironment(?:Variable|Strings)[AW]?|_{0,2}environ)\b'
                     r'(?:\s*\(\s*"([^"]*)")?')
C_IN_PY = re.compile(r'\b(?:secure_getenv|_?w?getenv(?:_s)?|_w?dupenv_s|GetEnvironment(?:Variable|Strings)[AW]?)\s*\(\s*"([^"]*)"')
C_MAIN_ENV = re.compile(r'\bmain\s*\([^)]*,[^)]*,[^)]*\)')
PY_READS = re.compile(r'\bos\.(?:environ\.get|getenv)\s*\(\s*(?:[\'"]([^\'"]*)[\'"])?'
                      r'|\bos\.environ\s*\[\s*(?:[\'"]([^\'"]*)[\'"]|[^\]]*)\s*\](?!\s*=(?!=))')
PLANTED = {
    'source': ('tests/support/planted.c', 'const char *mode = getenv("HOST_DELTA");\n'),
    'toolchain': ('.toolchain/runtime/planted.h', 'const char *other = getenv("C23_OTHER");\n'),
    'cases': ('tests/shared/cases/planted.toml', '[[case]]\nname = "planted"\nrun = ["planted"]\n'
              'env = { HOST_SWEEP = "1" }\nfalse = { env = { HOST_OTHER = "1" } }\nrows = [\n'
              '    { name = "planted", in = "+refuse malloc +env HOST_DELTA=1 planted", claims = {}, false = "planted" },\n]\n'),
    'exempt': {'name': 'C23_UNUSED', 'why': 'a planted name that nothing reads'},
}


def tracked(root, patterns):
    done = subprocess.run(['git', '-C', str(root), 'ls-files', '-z', '--'] + patterns, capture_output=True)
    if done.returncode:
        sys.exit('git ls-files: %s' % done.stderr.decode('utf-8', 'replace').strip())
    return [(name, (root / name).read_text(encoding='utf-8')) for name in sorted(done.stdout.decode('utf-8').split('\0'))
            if name and not name.endswith('.local.toml')]


def lines_of(files):
    return [('%s:%d' % (name, number), line) for name, text in files for number, line in enumerate(text.splitlines(), 1)]


def c_reads(files):
    found = [(at, hit.group(1)) for at, line in lines_of(files) for hit in C_READS.finditer(line)]
    return found + [(at, 'envp of main') for at, line in lines_of(files) if C_MAIN_ENV.search(line)]


def py_reads(files):
    found = [(at, hit.group(1)) for at, line in lines_of(files) for hit in C_IN_PY.finditer(line)]
    return found + [(at, hit.group(1) or hit.group(2)) for at, line in lines_of(files) for hit in PY_READS.finditer(line)]


def marked(text):
    names = []
    for line in str(text).splitlines():
        words = line.split()
        at = 0
        while at + 1 < len(words) and words[at].startswith('+'):
            if words[at] == '+env':
                names.append(words[at + 1].split('=', 1)[0])
            at += 2
    return names


def sets_in(files):
    found = []
    for name, text in files:
        data = tomllib.loads(text)
        found += [('%s [test] env' % name, key) for key in data.get('test', {}).get('env', {})]
        for number, case in enumerate(data.get('case', [])):
            where = '%s case %s' % (name, case.get('name', number))
            false = case.get('false', {}) if isinstance(case.get('false'), dict) else {}
            found += [('%s env' % where, key) for key in case.get('env', {})]
            found += [('%s false env' % where, key) for key in false.get('env', {})]
            texts = [case.get('stdin', ''), false.get('stdin', ''), case.get('helper', {}).get('stdin', '')]
            texts += [step.get('type', '') for step in case.get('script', []) + false.get('script', [])]
            texts += [row.get(key, '') for row in case.get('rows', []) for key in ('in', 'false')]
            found += [('%s +env' % where, key) for text in texts for key in marked(text)]
    return found


def scan(root, planted):
    exempt = tomllib.loads((root / 'tests' / 'shared' / 'env_exempt.toml').read_text(encoding='utf-8'))
    cases = tomllib.loads((root / '.toolchain' / 'project.toml').read_text(encoding='utf-8'))['test']['cases']
    reads_ok = {one['name']: one['why'] for one in exempt.get('read', []) if 'name' in one}
    files_ok = {one['file']: one['why'] for one in exempt.get('read', []) if 'file' in one}
    sets_ok = {one['name']: one['why'] for one in exempt.get('set', [])}
    sources = tracked(root, ['tests/*.c', 'tests/*.h'])
    runtime = tracked(root, ['.toolchain/runtime/*'])
    tools = tracked(root, ['.toolchain/tools/*.py'])
    configs = tracked(root, [cases + '/*.toml', '.toolchain/*.toml'])
    if planted:
        sources.append(PLANTED['source'])
        runtime.append(PLANTED['toolchain'])
        configs.append(PLANTED['cases'])
        reads_ok[PLANTED['exempt']['name']] = PLANTED['exempt']['why']
    reads = c_reads(sources)
    channels = c_reads(runtime) + py_reads(tools)
    sets = sets_in(configs)
    stray = [(at, name) for at, name in channels
             if name not in reads_ok and not (name is None and at.rsplit(':', 1)[0] in files_ok)]
    setting = [(at, name) for at, name in sets if name not in sets_ok]
    used = {name for _, name in channels} | {at.rsplit(':', 1)[0] for at, name in channels if name is None}
    unused = [name for name in list(reads_ok) + list(files_ok) if name not in used] + [
        name for name in sets_ok if name not in {one for _, one in sets}]
    print('scanned %d test sources, %d toolchain files and %d case files' % (len(sources), len(runtime) + len(tools),
                                                                           len(configs)))
    for at, name in reads:
        print('%s: a test source reads the environment: %s' % (at, name))
    for at, name in stray:
        print('%s: the toolchain reads a variable that is not exempt: %s' % (at, name))
    for at, name in setting:
        print('%s: a case sets a variable that is not exempt: %s' % (at, name))
    for name in unused:
        print('exempt %s: nothing uses it' % name)
    print('exempt: %d names and %d files, %d uses' % (len(reads_ok) + len(sets_ok), len(files_ok),
                                                      len(channels) + len([1 for _, name in sets if name in sets_ok])))
    print('a test source reads the environment: %s' % ('yes' if reads else 'no'))
    print('the toolchain reads a variable that is not exempt: %s' % ('yes' if stray else 'no'))
    print('a case sets a variable that is not exempt: %s' % ('yes' if setting else 'no'))
    print('an exempt entry is not used: %s' % ('yes' if unused else 'no'))


def main():
    root = Path(sys.argv[1])
    for number, line in enumerate(sys.stdin):
        kind, *rest = line.split()
        if kind != 'sources':
            sys.exit('no kind %s' % kind)
        print('row %d:' % (number + 1), flush=True)
        scan(root, bool(rest))
        print('row %d done' % (number + 1))
        print('', flush=True)


if __name__ == '__main__':
    main()

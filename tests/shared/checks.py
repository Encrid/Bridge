# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import functools
import re
import tomllib

# 5 checks of the texts of the tree. files maps a path to its text, and said gives the output of 1 run of a part.
# Each check gives its faults. The rule scans, tests/shared/scans.py, holds each of them.
C_CALLS = r'\b(?:secure_getenv|_?w?getenv(?:_s)?|_w?dupenv_s|GetEnvironment(?:Variable|Strings)[AW]?)'
C_READS = re.compile(r'(?:%s|\b_{0,2}environ)\b(?:\s*\(\s*"([^"]*)")?' % C_CALLS)
C_IN_PY = re.compile(r'(?<!os\.)' + C_CALLS + r'\s*\(\s*"([^"]*)"')
C_MAIN_ENV = re.compile(r'\bmain\s*\([^)]*,[^)]*,([^)]*)\)')
PY_READS = re.compile(r'\bos\.(?:environ\.(?:get|pop|setdefault)|getenv)\s*\(\s*(?:[\'"]([^\'"]*)[\'"]\s*(?=[,)]))?'
                      r'|\bos\.environ\s*\[\s*(?:[\'"]([^\'"]*)[\'"]|[^\]]*)\s*\](?!\s*=(?!=))'
                      r'|(?:[\'"]([^\'"]*)[\'"]|\w)\s+(?:not\s+)?in\s+os\.environ\b(?!\s*[.\[])|\bos\.path\.expandvars\s*\(')
ID = re.compile(r'\buint64_t (\w*id|target|source|holder|entity);|\buint32_t from;')
STRUCT = re.compile(r'typedef struct \{([^}]*)\} (bridge_\w+_t);')
GIVEN = re.compile(r'\buint64_t id\b|const uint64_t \*ids\b')
AT = {'declare': 'declaration', 'add_system': 'system_statement', 'observe': 'observer_statement', 'describe': 'lookup',
      'find': 'lookup', 'holders': 'holders', 'clone': 'clone', 'resize': 'resize'}
TRIAL = re.compile(r'^refused: (\S+) of ([^:]+): (.*)$', re.M)
PART = re.compile(r'(<[^>]+>)')
HOST, ABI = 'include/bridge.h', 'include/bridge_abi.h'
CASES = 'tests/shared/cases/'
NEED = re.compile(r'\brules_need\(')
LOST = re.compile(r'return \((?:false|\w+_fail\(.*)')
RUNNER = 'tests/rules/rules_run.c'


@functools.cache
def reads_of(name, text, patterns):
    return [('%s:%d' % (name, text.count('\n', 0, hit.start()) + 1), next(filter(None, hit.groups()), None))
            for pattern in patterns for hit in pattern.finditer(text)]


def reads_in(files, patterns):
    return [one for name, text in files for one in reads_of(name, text, patterns)]


def marked(text):
    words = str(text).split()
    return [words[at + 1].split('=', 1)[0] for at, word in enumerate(words[:-1]) if word == '+env']


@functools.cache
def sets_in(name, text):
    data = tomllib.loads(text)
    found = [(name, key) for key in data.get('test', {}).get('env', {})]
    for case in data.get('case', []):
        falses = case.get('false', {})
        both = [case, *[one for one in (falses if isinstance(falses, list) else [falses]) if isinstance(one, dict)]]
        found += [(name, key) for one in both for key in one.get('env', {})]
        texts = [one.get('stdin', '') for one in (*both, case.get('helper', {}))]
        texts += [step.get('type', '') for one in both for step in one.get('script', [])]
        texts += [row.get(key, '') for row in case.get('rows', []) for key in ('in', 'false')]
        found += [(name, key) for text in texts for key in marked(text)]
    return found


# A read whose name the code computes is exempt only if the entry of its file states its line. An entry states each such
# line 1 time for each read. named gets the reads, and gives each one a name and the lines that no read has.
def named(files, reads, entries):
    left, found = {one['file']: list(one['lines']) for one in entries if 'file' in one}, []
    for at, name in reads:
        path, _, number = at.rpartition(':')
        if name is None:
            name = files[path].split('\n')[int(number) - 1].strip()
            if name in left.get(path, []):
                left[path].remove(name)
                name = path
        found.append((at, name))
    return found, ['exempt %s: no read has the line: %s' % (path, line) for path, lines in left.items() for line in lines]


# A test source reads no variable. The toolchain reads, and a case sets, only those of env_exempt.toml.
def environment(files, _):
    exempt = tomllib.loads(files['tests/shared/env_exempt.toml'])
    reads_ok = [one.get('name', one.get('file')) for one in exempt.get('read', [])]
    sets_ok = [one['name'] for one in exempt.get('set', [])]
    names = {place: [one for one in files.items() if re.fullmatch(place, one[0])] for place in (
        r'tests/.*\.[ch]', r'\.toolchain/runtime/.*', r'\.toolchain/tools/.*\.py', r'(?:%s|\.toolchain/).*\.toml' % CASES)}
    sources, runtime, tools, configs = names.values()
    channels, stale = named(files, reads_in(runtime, (C_READS, C_MAIN_ENV)) + reads_in(tools, (C_IN_PY, PY_READS)), exempt.get('read', []))
    sets = [one for name, text in configs for one in sets_in(name, text)]
    faults = stale + ['%s: a test source reads the environment: %s' % one for one in reads_in(sources, (C_READS, C_MAIN_ENV))]
    faults += ['%s: the toolchain reads a variable that is not exempt: %s' % one for one in channels if one[1] not in reads_ok]
    faults += ['%s: a case sets a variable that is not exempt: %s' % one for one in sets if one[1] not in sets_ok]
    for exempted, used in ((reads_ok, channels), (sets_ok, sets)):
        faults += ['exempt %s: nothing uses it' % name for name in exempted if name not in {one for _, one in used}]
    return faults


def calls_of(files):
    return re.findall(r'^BRIDGE_API[^;(]*?\b(bridge_\w+)\(([^;]*)\);', files[HOST], re.M) + re.findall(
        r'^    \w+ \(\*(\w+)\)\(([^;]*)\);', files[ABI], re.M)


# The part stray tries each call that takes the id of an entity, alone or in a struct that the call only reads.
def strays(files, said):
    structs = STRUCT.findall(files[HOST] + files[ABI])
    types = [name for body, name in structs if ID.search(body)]
    wanted, faults = set(), []
    for name, given in calls_of(files):
        place = 'bridge_%s_t' % AT.get(name, '') if 'uint32_t at' in given else ''
        if place and place not in {one for _, one in structs}:
            faults.append('no struct is known for the place that the entry %s gets' % name)
        if place in types or GIVEN.search(given) or any(re.search(
                r'(const %s \*|\b%s \w+$)' % (one, one), part.strip()) for one in types for part in given.split(',')):
            wanted.add(name)
    tried = {name for line in said.splitlines() if line.startswith('stray: tried ') for name in line.split()[2:]}
    faults += ['the call %s takes an id, and the rule does not try it' % name for name in wanted - tried]
    return faults + ['the rule tries %s, which takes no id' % name for name in tried - wanted]


def headings_of(files, doc):
    text = files[doc].split('\n## Messages\n', 1)[1].split('\n## ', 1)[0]
    parts = re.split(r'^### (.*)$', text, flags=re.M)
    return {(doc, name): re.findall(r'^- `(.*)`$', body, re.M) for name, body in zip(parts[1::2], parts[2::2])}


def is_said(refusal, texts):
    wanted = re.compile(''.join('.+' if PART.fullmatch(part) else re.escape(part) for part in PART.split(refusal)))
    return any(wanted.search(text) for text in texts)


# The rule refused has a trial for each call and each refusal, or refusals.toml states why it has none.
def refusals(files, said):
    stated = tomllib.loads(files['tests/shared/refusals.toml'])
    trials = TRIAL.findall(said)
    names, texts = {name for name, _, _ in trials}, [text for _, _, text in trials]
    tried = {call for _, of, _ in trials for call in of.split()}
    reads, calls = [name for row in stated['reads'] for name in row['calls']], [name for name, _ in calls_of(files)]
    groups = {(group['doc'], group['heading']): group for group in stated['group']}
    found = {key: text for doc in sorted({doc for doc, _ in groups}) for key, text in headings_of(files, doc).items()}
    faults = ['the call %s has no trial' % name for name in calls if name not in tried and name not in reads]
    faults += ['the call %s has a trial or is no call, and the list states it' % name
               for name in reads if name in tried or name not in calls]
    faults += ['%s, %s: the list does not state this heading' % key for key in found if key not in groups]
    faults += ['%s, %s: the document has no such heading' % key for key in groups if key not in found]
    for key in [key for key in found if key in groups]:
        group = groups[key]
        left = [text for text in found[key] if 'rest' not in group or not is_said(text, texts)]
        count = group.get('rest', group.get('count'))
        if len(left) != count:
            faults.append('%s, %s: %d refusals share a trial, and the list states %d' % (*key, len(left), count))
        if count and group.get('trial') not in names and 'why' not in group:
            faults.append('%s, %s: there is no trial %s, and no reason' % (*key, group.get('trial')))
    return faults


# A run selects each cut of bridge_cuts.def, and each name that a run selects is a cut. The sources have the same names.
# A case runs each rule of rules_parts.c, so no share of the table of the cuts is left out.
def cuts(files, _):
    listed = [name for line in files['src/bridge/bridge_cuts.def'].replace('\\\n', ' ').splitlines() if line.startswith('#define BRIDGE_CUTS_')
              for name in re.findall(r'\bX\((\w+)\)', line.split(')', 1)[1])]
    picks = re.findall(r'^    \{ "(\w+)",', files['tests/rules/rules_cuts_table.c'], re.M)
    for case in tomllib.loads(files[CASES + 'rules.toml'])['case']:
        falses = [case.get('false', []), *(row.get('false', []) for row in case.get('rows', []))]
        for one in [one for each in falses for one in (each if isinstance(each, list) else [each])]:
            text = ' '.join(one.get('run', [])) if isinstance(one, dict) else one
            picks += re.findall(r' --cut (\w+)', text) + re.findall(r' (?:guarded|fenced|hedged|railed|fronted|banked|walled|moated|gated) .* (\w+)$', text)
    used = {name for path, text in files.items() if path.startswith('src/') and path != 'src/bridge/bridge_cut.h'
            for name in re.findall(r'\bBRIDGE_CUT\(\s*(\w+)\s*\)', text)}
    faults = ['the cut %s is selected by no run' % name for name in listed if name not in picks]
    faults += ['the cut %s is in the sources or in the list, and not in both' % name for name in used ^ set(listed)]
    ruled = re.findall(r'"rule", "([\w-]+)"', files[CASES + 'rules.toml'])
    parts = re.findall(r'^    \{ "([\w-]+)", "[\w-]+",', files['tests/rules/rules_parts.c'], re.M)
    faults += ['no case runs the rule %s' % name for name in dict.fromkeys(parts) if name not in ruled]
    return faults + ['a run selects %s, which is no cut' % name for name in picks if name not in (*listed, 'none')]


def call_at(text, at):
    depth = 0
    for end in range(text.index('(', at), len(text)):
        depth += {'(': 1, ')': -1}.get(text[end], 0)
        if not depth:
            break
    return text[at:end]


# The conditions of the line: each line above it with a smaller indent, which is no for, up to the start of the function.
def above(lines, at):
    indent, found = len(lines[at]) - len(lines[at].lstrip()), []
    while indent > 4 and at:
        at -= 1
        line = lines[at]
        now = len(line) - len(line.lstrip())
        if line.strip() and now % 4 == 0 and now < indent and re.match(r'(?:if|else|while|do|switch|for|case|default|\})\b|\}', line.strip()):
            indent = now
            found += [line.strip()] * (not line.strip().startswith('for '))
    return found


# A need stands where each run of its function comes: in no branch, after no return but that of a failure, and with a
# count that the need itself does not change. Else no seed tells a need that no seed reaches, and the part passes.
@functools.cache
def silent(name, text):
    faults, lines = [], text.split('\n')
    offsets = [0]
    for line in lines:
        offsets.append(offsets[-1] + len(line) + 1)
    start = 0
    for at, line in enumerate(lines):
        start = at if line == '{' else start
        if not NEED.search(line) or line.startswith('void '):
            continue
        why = 'in a branch' if above(lines, at) else 'after a return that is no failure' if any(
            re.match(r'\s+return\b', one) and not LOST.match(one.strip()) for one in lines[start:at]) else \
            'with a count that it changes' if re.search(r'\+\+|--', call_at(text, offsets[at])) else ''
        faults += ['%s:%d: a need stands %s' % (name, at + 1, why)] * bool(why)
    return faults


def needs(files, _):
    return [one for name, text in files.items() if re.fullmatch(r'tests/rules/.*\.c', name) and name != RUNNER
            for one in silent(name, text)]

# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import re
import subprocess

import checks

# The rule of the 5 checks of checks.py. The tree itself has no fault of them. Each seed plants changes in the texts of
# the tree and in the output of the rules. A check gives exactly the faults of the changes, and no fault for a change
# that breaks nothing.
KINDS = ('environment', 'strays', 'refusals', 'cuts', 'needs')
RUNS = {'strays': 'stray', 'refusals': 'refused'}
C_FORMS = ('getenv("%s")', 'secure_getenv( "%s" )', '_wgetenv("%s")', 'GetEnvironmentVariableA("%s", 0, 0)', '_dupenv_s("%s")')
PY_FORMS = ("os.environ.get('%s')", 'os.getenv("%s", 1)', "os.environ['%s'] == 1", "C = 'getenv(\"%s\")'",
            "os.environ.pop('%s', 1)", "os.environ.setdefault('%s' , 1)", "a = '%s' in os.environ", "if '%s' not in os.environ:")
CASE = '[[case]]\nname = "planted"\n'
CASE_FORMS = (
    '[test]\nenv = { %s = "1" }\n', CASE + 'env = { %s = "1" }\n', CASE + 'false = { env = { %s = "1" } }\n',
    CASE + 'false = [{ run = ["a"] }, { env = { %s = "1" } }]\n', CASE + 'stdin = "+refuse malloc +env %s=1 run"\n',
    CASE + 'rows = [{ name = "a", in = "+env %s=1 run" }]\n', CASE + 'rows = [{ name = "a", in = "b", false = "+env %s=1" }]\n',
    CASE + 'script = [{ type = "+env %s=1 run" }]\n', CASE + 'helper = { stdin = "+env %s=1 run" }\n')
ID_FORMS = ('uint64_t id', 'const uint64_t *ids, uint32_t count', 'const planted_t *given', 'bridge_world_t *w, planted_t given')
RANGES = ('guarded', 'fenced', 'hedged', 'railed', 'fronted', 'banked', 'walled', 'moated', 'gated')
NEED_FORMS = {
    'in a branch': ('    if (seen)\n        rules_need("a", 1);\n', '    for (;;) {\n        if (seen\n            && 1) {\n            rules_need("a", 1);\n',
                    '    if (seen)\n        return (false);\n    else\n        rules_need("a",\n            seen);\n'),
    'after a return that is no failure': (
        '    if (seen)\n        return (true);\n    rules_need("a", 1);\n', '    if (seen)\n        return;\n    rules_need("a", 1);\n',
        '    if (seen)\n        return (load(seen));\n    for (;;)\n        rules_need("a", 1);\n'),
    'with a count that it changes': ('    rules_need("a", ++seen);\n', '    rules_need("a",\n        seen++);\n'),
    '': ('    rules_need("a", seen);\n', '    for (;;)\n        rules_need(A[i], seen[i]);\n',
         '    if (seen)\n        return (false);\n    rules_need("a", 1);\n', '    if (seen)\n        seen++;\n    rules_need("a", 1);\n',
         '    if (seen)\n        return (kept_fail(t, "a",\n            1));\n    rules_need("a", 1);\n')}
CUTS = {
    'branch': (("'in a branch' if above(lines, at)", "'in a branch' if False"),),
    'return': (('not LOST.match(one.strip())', 'False'),),
    'failure': (('not LOST.match(one.strip())', 'True'),),
    'changed': (("if re.search(r'\\+\\+|--'", "if False and re.search(r'\\+\\+|--'"),),
    'loop': (("[line.strip()] * (not line.strip().startswith('for '))", '[line.strip()]'),),
    'exempt': (("if one[1] not in reads_ok]", 'if False]'),),
    'computed': (('            if name in left.get(path, []):\n', '            if path in left:\n                left[path].append(name)\n'),),
    'message': (("for row in case.get('rows', []))]", "for row in case.get('rows', []) if row.get('kind') != 'message')]"),),
    'range': (('|railed|', '|'),),
    'first range': (('(?:guarded|', '(?:'),),
    'popped': (('get|pop|', 'get|'),),
    'asked': ((r"|\w)\s+(?:not\s+)?in\s", r"|\w)\s+in\s"),),
    'expanded': ((r'|\bos\.path\.expandvars\s*\(', ''),),
    'joined': ((r'\s*(?=[,)])', ''),),
    'stale': (("faults = stale + ['%s: a test", "faults = ['%s: a test"),),
    'sources': (('for one in reads_in(sources, (C_READS, C_MAIN_ENV))]', 'for one in reads_in(sources, (C_READS,))]'),),
    'python': (('reads_in(tools, (C_IN_PY, PY_READS))', 'reads_in(tools, (PY_READS,))'),),
    'sets': (('if one[1] not in sets_ok]', 'if False]'),),
    'unused': (('for name in exempted if name', 'for name in () if name'),),
    'id': (('GIVEN.search(given) or ', ''),),
    'struct': (('for one in types for part in given', 'for one in () for part in given'),),
    'tried': (("for name in tried - wanted]", 'for name in ()]'),),
    'place': (("        if place and place not in", '        if False and place not in'),),
    'call': (("for name in calls if name not in tried", 'for name in () if name not in tried'),),
    'reads': (('for name in reads if name in tried or', 'for name in reads if'),),
    'heading': (('for key in found if key not in groups]', 'for key in ()]'),),
    'gone': (('for key in groups if key not in found]', 'for key in ()]'),),
    'count': (('        if len(left) != count:', '        if len(left) < count:'),),
    'said': ((" or not is_said(text, texts)]", ']'),),
    'trial': (("        if count and group", '        if False and group'),),
    'selected': (('for name in listed if name not in picks]', 'for name in ()]'),),
    'both': (('for name in used ^ set(listed)]', 'for name in set(listed) - used]'),),
    'unread': (('for name in used ^ set(listed)]', 'for name in used - set(listed)]'),),
    'ruled': (('for name in dict.fromkeys(parts) if name not in ruled]', 'for name in ()]'),),
    'no cut': (("for name in picks if name not in (*listed, 'none')]", 'for name in ()]'),),
}
GIVEN = {}


def prepared(root, program):
    done = subprocess.run(['git', '-C', str(root), 'ls-files', '-z'], capture_output=True, check=True)
    wanted = re.compile(r'tests/.*\.[ch]|tests/shared/.*\.toml|\.toolchain/.*\.(?:toml|h|c|py)|docs/extern/.*|include/.*|'
                        r'src/.*\.[ch]|src/bridge/bridge_cuts\.def')
    names = [name for name in done.stdout.decode('utf-8').split('\0') if wanted.fullmatch(name) and (root / name).is_file()]
    GIVEN['files'] = {name: (root / name).read_text(encoding='utf-8') for name in names if not name.endswith('.local.toml')}
    for check, part in RUNS.items():
        GIVEN[check] = subprocess.run([program, part, '--seeds', '1', '--docs', str(root / 'docs' / 'extern')],
                                      capture_output=True, check=True).stdout.decode('utf-8', 'replace')


def drawn(draw):
    return draw.choice((*KINDS, 'refusals', 'cuts', 'cuts')), [(draw.random(), draw.random(), draw.random()) for _ in range(draw.choice((0, 1, 1, 2, 3)))]


def of(many, part):
    return many[int(part * len(many))]


def plant_environment(files, said, at, kind, one, two):
    name, place = 'PLANTED_%d' % at, of(('source', 'runtime', 'python', 'case', 'unused', 'main', 'harmless', 'computed', 'stale'), kind)
    if place == 'unused':
        files['tests/shared/env_exempt.toml'] += '\n[[%s]]\nname = "%s"\nwhy = "a"\n' % (of(('read', 'set'), one), name)
        return ['exempt %s: nothing uses it' % name], said
    if place == 'stale':
        exempt = 'tests/shared/env_exempt.toml'
        files[exempt] = files[exempt].replace('lines = [', 'lines = ["%s",' % name, 1)
        return ['exempt .toolchain/tools/build.py: no read has the line: ' + name], said
    if place == 'computed':
        path = of(('.toolchain/tools/build.py', '.toolchain/tools/planted_%d.py' % at), one)
        line = of(('a = os.environ[%s]', 'os.getenv(%s)', 'b = os.environ.get(%s, 1)', 'os.environ.pop(%s)', "c = os.environ.get('A' + %s)",
                   'if %s in os.environ:', "os.path.expandvars('$%s')", "os.environ['A' + %s]"), two) % name
        files[path] = files.get(path, '') + '    ' + line + '\n'
        return ['%s:%d: the toolchain reads a variable that is not exempt: %s' % (path, files[path].count('\n'), line)], said
    path, forms, text = {
        'source': ('tests/planted_%d.c' % at, C_FORMS, 'a test source reads the environment'),
        'runtime': ('.toolchain/runtime/planted_%d.h' % at, C_FORMS, 'the toolchain reads a variable that is not exempt'),
        'python': ('.toolchain/tools/planted_%d.py' % at, PY_FORMS, 'the toolchain reads a variable that is not exempt'),
        'case': (checks.CASES + 'planted_%d.toml' % at, CASE_FORMS, 'a case sets a variable that is not exempt'),
        'main': ('tests/planted_%d.c' % at, ('int main(int c, char **v, char **%s)',), 'a test source reads the environment'),
        'harmless': ('.toolchain/tools/planted_%d.py' % at, ("os.environ['%s'] = 1", 'environ(%s)'), '')}[place]
    lines = int(two * 4)
    files[path] = ('' if place == 'case' else '\n' * lines) + of(forms, one) % name + '\n'
    if not text:
        return [], said
    where = path if place == 'case' else '%s:%d' % (path, lines + 1)
    return ['%s: %s: %s' % (where, text, ' char **' + name if place == 'main' else name)], said


def plant_strays(files, said, at, kind, one, two):
    name, place = 'planted_%d' % at, of(('host', 'entry', 'tried', 'at', 'harmless'), kind)
    files[checks.HOST] += '\ntypedef struct {\n    %s;\n} bridge_%s_t;\n' % (
        of(('uint64_t entity', 'uint64_t source_id', 'uint32_t from'), two), name)
    if place == 'tried':
        return ['the rule tries %s, which takes no id' % name], said + '\nstray: tried %s\n' % name
    given = 'uint32_t at' if place == 'at' else 'uint32_t id, bridge_%s_t *out' % name if place == 'harmless' else of(
        ID_FORMS, one).replace('planted_t', 'bridge_%s_t' % name)
    if place == 'host' or place == 'harmless' and one < 0.5:
        name = 'bridge_' + name
        files[checks.HOST] += '\nBRIDGE_API void %s(%s);\n' % (name, given)
    else:
        files[checks.ABI] += '\n    void (*%s)(%s);\n' % (name, given)
    if place in ('at', 'harmless'):
        return ['no struct is known for the place that the entry %s gets' % name] * (place == 'at'), said
    if two < 0.3:
        return [], said + '\nstray: tried %s\n' % name
    return ['the call %s takes an id, and the rule does not try it' % name], said


def plant_refusals(files, said, at, kind, one, two):
    path, name = 'tests/shared/refusals.toml', 'planted_%d' % at
    groups = checks.tomllib.loads(GIVEN['files'][path])['group'][at::3]
    place = of(('call', 'reads', 'heading', 'gone', 'refusal', 'refusal', 'said', 'trial'), kind)
    group = of([group for group in groups if place != 'trial' or 'trial' in group], one)
    key, title = '%s, %s: ' % (group['doc'], group['heading']), '### %s\n' % group['heading']
    if place == 'call':
        files[checks.ABI] += '\n    void (*%s)(uint32_t a);\n' % name
        return ['the call %s has no trial' % name], said
    if place == 'reads':
        name = of((name, 'bridge_write', 'attach'), one)
        files[path] = files[path].replace('reads = [', 'reads = [{ why = "a", calls = ["%s"] },' % name)
        return ['the call %s has a trial or is no call, and the list states it' % name], said
    if place == 'gone':
        files[path] += '\n[[group]]\ndoc = "%s"\nheading = "%s"\ncount = 0\n' % (group['doc'], name)
        return ['%s, %s: the document has no such heading' % (group['doc'], name)], said
    head, title, rest = files[group['doc']].partition(title)
    if place == 'heading':
        files[group['doc']] = '%s### %s\n\n%s%s' % (head, name, title, rest)
        return ['%s, %s: the list does not state this heading' % (group['doc'], name)], said
    if place == 'trial':
        if 'refused: %s of ' % group['trial'] not in said:
            return [], said
        said = re.sub(r'(?m)^refused: %s of ' % re.escape(group['trial']), 'refused: %s of ' % name, said)
        same = [one for one in checks.tomllib.loads(GIVEN['files'][path])['group']
                if one.get('trial') == group['trial']]
        return ['%s, %s: there is no trial %s, and no reason' % (one['doc'], one['heading'], one['trial'])
                for one in same if 'why' not in one and one.get('rest', one.get('count'))], said
    count = group.get('rest', group.get('count')) + 1
    text = 'a planted text <number> %s' % name
    if place == 'said':
        said += '\nrefused: planted of bridge_write: the call says a planted text 12 %s\n' % name
    files[group['doc']] = '%s%s\n- `%s`\n%s' % (head, title, text, rest)
    if place == 'said' and 'rest' in group:
        return [], said
    return [key + '%d refusals share a trial, and the list states %d' % (count, count - 1)], said


def plant_cuts(files, said, at, kind, one, two):
    table, listed = 'tests/rules/rules_cuts_table.c', 'src/bridge/bridge_cuts.def'
    name, place = 'planted_%d' % at, of(('cut', 'source', 'row', 'false', 'false', 'false', 'none', 'rule', 'dropped', 'dropped'), kind)
    if place == 'cut':
        files[listed] = files[listed].replace('_ABI(X) X(', '_ABI(X) X(%s) X(' % name, 1)
        return ['the cut %s is selected by no run' % name, 'the cut %s is in the sources or in the list, and not in both' % name], said
    if place == 'source':
        files['src/planted_%d.c' % at] = of(('int a = BRIDGE_CUT(%s);\n', '#define A !BRIDGE_CUT(%s)\n', 'int a = BRIDGE_CUT( %s );\n'), one) % name
        return ['the cut %s is in the sources or in the list, and not in both' % name], said
    if place in ('row', 'none'):
        files[table] += '\n    { "%s", "world --seeds 1" },\n' % ('none' if place == 'none' else name)
        return ['a run selects %s, which is no cut' % name] * (place == 'row'), said
    path = checks.CASES + 'rules.toml'
    if place == 'rule':
        rule = of(list(dict.fromkeys(re.findall(r'"rule", "([\w-]+)"', files[path]))), one)
        files[path] = files[path].replace('"rule", "%s"' % rule, '"rule", ""')
        return ['no case runs the rule %s' % rule], said
    if place == 'false':
        ranged = 'false = [%s]\n' % ', '.join('{ run = ["rules", "%s", "--seeds", "1", "%%s"] }' % one for one in RANGES)
        form = of((
            'false = { run = ["rules", "--cut", "%s"] }\n', 'false = [{ run = ["rules", "--cut", "%s"] }]\n',
            'rows = [{ name = "b", in = "c", false = "world --cut %s" }]\n',
            'rows = [{ name = "b", kind = "message", in = "c", false = "world --cut %s" }]\n', *2 * (ranged,)), one)
        files[path] += '\n[[case]]\nname = "a"\n' + form.replace('%s', name)
        return ['a run selects %s, which is no cut' % name] * form.count('%s'), said
    cut = of(re.findall(r'X\((\w+)\)', files[listed])[at::3], one)
    had = re.search(r'(?m)^    \{ "%s",.*\n' % cut, files[table])
    files[table] = re.sub(r'(?m)^    \{ "%s",.*\n' % cut, '', files[table])
    lost = had and not re.search(r'(?:--cut|"--build", "[^"]*)",? "?%s"' % cut, files[path])
    return ['the cut %s is selected by no run' % cut] * bool(lost), said


def plant_needs(files, said, at, kind, one, two):
    why, path = of(list(NEED_FORMS), kind), 'tests/%s/planted_%d.c' % (of(('rules', 'rules', 'rules', 'modules'), two), at)
    head = 'static bool planted(void)\n{\n    static uint32_t seen;\n\n' * (1 + int(one * 7) % 2)
    text = head.replace('\n\nstatic', '\n\n}\n\nstatic') + of(NEED_FORMS[why], one)
    files[path] = text + '}\n'
    line = text.count('\n', 0, text.index('rules_need(')) + 1
    return ['%s:%d: a need stands %s' % (path, line, why)] * (why != '' and '/rules/' in path), said


def judged(module, _, folder, given, reach):
    check, changes = given
    files, said, want = dict(GIVEN['files']), GIVEN.get(check, ''), []
    for at, change in enumerate(changes):
        faults, said = globals()['plant_' + check](files, said, at, *change)
        want += faults
        reach['a change that breaks nothing'] += not faults
    reach['faults of ' + check] += bool(want)
    reach['the tree itself'] += not changes
    got = getattr(module, check)(files, said)
    return [] if sorted(got) == sorted(want) else ['%s: it says %s, and the model has %s' % (check, sorted(got), sorted(want))]


RULES = {'scans': ('tests/shared/checks.py', drawn, judged, 40, (
    *('faults of ' + kind for kind in KINDS), 'a change that breaks nothing', 'the tree itself'), CUTS)}

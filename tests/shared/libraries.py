# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import struct

# The rule of tools/deps.py: docs/tools/deps.py.md. Each seed draws a library of Windows, Linux or macOS, with imports
# and with names that are none, and writes its bytes. It draws the list of the document too, and the arguments. The
# model gives each line and the status, from what it drew.
SYSTEMS = {'windows': ('dll', {'x86_64': 0x8664, 'aarch64': 0xaa64}), 'linux': ('so', {'x86_64': 62, 'aarch64': 183}),
           'macos': ('dylib', {'x86_64': 0x01000007, 'aarch64': 0x0100000c})}
SUFFIXES = tuple(end for end, _ in SYSTEMS.values())
WORDS = {'windows': ('windows', 'every'), 'linux': ('linux', 'posix', 'every'), 'macos': ('macos', 'posix', 'every')}
ROWS = ('every', 'posix', *SYSTEMS, *(system + '_' + one for system in SYSTEMS for one in ('x86_64', 'aarch64')))
HEAD = '## The imports'
CUTS = {
    'lower': ((').lower()', ')'),),
    'by number': (('if not value >> 63:', 'if True:'),),
    'lookup': (('offset(lookup or first)', 'offset(lookup)'),),
    'defined': (('if name and not section:', 'if name:'),),
    'dynamic': (('if head[1] != 11:', 'if head[1] not in (2, 11):'),),
    'flags': (('if flags & 0x0f == 1:', 'if flags & 0x01:'),),
    'prefix': ((".removeprefix('_')", ".lstrip('_')"),),
    'processor': (('if machine not in PROCESSORS:', 'if False:'),),
    'words': ((' if row[0] in kinds}', '}'),),
    'one': (('SYSTEMS[system] + (one,)', 'SYSTEMS[system]'),),
    'pattern': (('any(fnmatch.fnmatchcase(a, k) for k in known)', 'a in known'),),
    'probes': (('[] if probed else sorted', 'sorted'),),
    'unused': (('sorted(k for k in known if', 'sorted(k for k in () if'),),
    'differ': (("sys.exit('deps.py: the imports of", "print('deps.py: the imports of"),),
    'debug': (("if built.name.endswith('-debug') and check:", 'if False:'),),
    'debug alone': (("endswith('-debug') and check", "endswith('-debug')"),),
    'branches': (("PROBED = ('leaks', 'branches')", "PROBED = ('leaks',)"),),
    'section': (("r'^## The imports\\n.*?^", "r'^"),),
    'folder': (("for argument in sys.argv[1:] if argument != '--check'", 'for argument in sys.argv[1:]'),),
    'unread': (('if not LIST.is_file():', 'if False:'),),
    'blockless': (('if not block:', 'if False:'),),
    'alone': (('alone = named.is_file()', 'alone = False'),),
    'first': (('imports(found[0])', 'imports(found[-1])'),),
}


def drawn(draw):
    system = draw.choice(tuple(SYSTEMS))
    names = ['%s%s_%d' % (draw.choice(('', '', '_')), word, draw.randrange(3))
             for word in draw.sample(('open', 'read', 'send', 'wait', 'map', 'free'), draw.randint(1, 5))]
    found = [(draw.choice(('KERNEL32.dll', 'ntdll.dll')) if system == 'windows' else '', name) for name in names]
    odd = [(draw.randrange(4), 'odd_%d' % at) for at in range(draw.randint(0, 3))]
    processor = draw.choice(('x86_64', 'aarch64')) if draw.random() < 0.95 else ''
    mine = WORDS[system] + (system + '_' + processor,)
    rows = []
    for name in names:
        if draw.random() < 0.97:
            rows.append((draw.choice(mine), draw.choice((name, name, name[:-1] + '*'))))
    for _ in range(draw.randint(0, 3)):
        word = draw.choice(ROWS)
        if word not in mine or draw.random() < 0.3:
            rows.append((word, 'other_%d' % draw.randrange(3)))
    draw.shuffle(rows)
    args = ('check',) * 8 + ('check first',) * 2 + ('none',) * 2 + ('no folder', 'empty', 'file')
    return {'system': system, 'processor': processor, 'found': found, 'odd': odd, 'rows': rows,
            'gap': draw.choice((0, draw.randrange(64))), 'late': draw.random() < 0.5,
            'list': draw.choice(('here',) * 14 + ('gone', 'bare')),
            'parent': draw.choice(('build', 'build', 'leaks', 'branches')), 'debug': draw.random() < 0.15,
            'more': draw.random() < 0.2, 'args': draw.choice(args)}


def pe(one):
    base, data, tables, thunks = 0x1000, bytearray(), [], {}

    def put(what):
        data.extend(what + b'\0' * (-len(what) % 8))
        return base + len(data) - len(what) - (-len(what) % 8)
    put(b'\xff' * one['gap'])
    for library, name in one['found']:
        thunks.setdefault(library, []).append(put(struct.pack('<H', 7) + name.encode() + b'\0'))
    for library, mine in thunks.items():
        mine += [1 << 63 | 5 for kind, _ in one['odd'] if kind]
        at = put(struct.pack('<%dQ' % (len(mine) + 1), *mine, 0))
        # A bound library keeps its names in the first table, and holds addresses in the second one.
        bound = at if one['late'] else put(struct.pack('<QQ', 0x7ff000001000, 0))
        tables.append((0 if one['late'] else at, 0, 0, put(library.encode() + b'\0'), bound))
    at = put(b''.join(struct.pack('<IIIII', *table) for table in [*tables, (0,) * 5]))
    head = bytearray(0x400)
    head[:2] = b'MZ'
    struct.pack_into('<I', head, 0x3c, 0x80)
    struct.pack_into('<4sHH', head, 0x80, b'PE', SYSTEMS['windows'][1].get(one['processor'], 0x1c0), 2)
    struct.pack_into('<H', head, 0x80 + 20, 240)
    struct.pack_into('<I', head, 0x80 + 24 + 120, at)
    struct.pack_into('<8sIIII', head, 0x80 + 24 + 240, b'.first', 0x10, 0x800, 0x10, 0x3f0)
    struct.pack_into('<8sIIII', head, 0x80 + 24 + 280, b'.second', len(data), base, len(data), 0x400)
    return bytes(head + data)


def named(names):
    text, places = b'\0', []
    for name in names:
        places.append(len(text))
        text += name.encode() + b'\0'
    return text, places


def elf(one):
    names, odd = [name for _, name in one['found']], one['odd']
    text, places = named(names + [name for _, name in odd])
    # The kinds of a name that is no import: one that a section defines, one with no name, and one of another table.
    dynamic = [(at, 0x12, 0, 0, 0, 0) for at in places[:len(names)]]
    other = [(0, 0, 0, 0, 0, 0)]
    for (kind, _), at in zip(odd, places[len(names):]):
        (other if kind == 0 else dynamic).append((0 if kind == 1 else at, 0x12, 0, 0 if kind < 2 else 3, 0, 0))
    parts = [text, *(b''.join(struct.pack('<IBBHQQ', *row) for row in rows) for rows in (dynamic, other))]
    at, body, heads = 0x40, b'', [(0,) * 10]
    for kind, part in zip((3, 11, 2), parts):
        heads.append((0, kind, 0, 0, at + len(body), len(part), 1, 0, 8, 24))
        body += part + b'\0' * (-len(part) % 8)
    head = bytearray(0x40)
    head[:4] = b'\x7fELF'
    struct.pack_into('<H', head, 18, SYSTEMS['linux'][1].get(one['processor'], 3))
    struct.pack_into('<Q', head, 0x28, at + len(body))
    struct.pack_into('<HH', head, 0x3a, 64, len(heads))
    return bytes(head) + body + b''.join(struct.pack('<IIQQQQIIQQ', *row) for row in heads)


def macho(one):
    names, odd = ['_' + name for _, name in one['found']], one['odd']
    text, places = named(names + ['_' + name for _, name in odd] + ['_in no table of symbols'])
    rows = [(at, 0x01, 0, 0, 0) for at in places[:len(names)]]
    # The kinds of a name that is no import: a local one, one that a section defines, a private one and one of debug.
    rows += [(at, (0x0e, 0x0f, 0x1f, 0x24)[kind], 1, 0, 8) for (kind, _), at in zip(odd, places[len(names):])]
    start = 32 + 24 * (1 + one['late'])
    ends = start + 16 * len(rows)
    other = struct.pack('<IIIIII', 0x0b, 24, ends + len(text), 1, ends, 0) if one['late'] else b''
    head = struct.pack('<IIIIIIII', 0xfeedfacf, SYSTEMS['macos'][1].get(one['processor'], 12), 0, 6,
                       1 + bool(other), len(other) + 24, 0, 0)
    table = struct.pack('<IIIIII', 2, 24, start, len(rows), ends, len(text))
    return head + other + table + b''.join(struct.pack('<IBBHQ', *row) for row in rows) + text \
        + struct.pack('<IBBHQ', places[-1], 0x01, 0, 0, 0)


def document(one):
    rows = ''.join('%s %s\n' % row for row in one['rows'])
    block = '```text\n%s\n```\n' % rows
    return '# A page\n\n## Before\n\n```text\nevery before_1\n```\n\n%s\n\nText.\n\n%s' % (
        HEAD if one['list'] == 'here' else '## No imports', block)


def matches(row, name):
    return name.startswith(row[:-1]) if row.endswith('*') else name == row


def told(one, folder, library, reach):
    checks = one['args'] != 'none'
    if one['args'] == 'no folder':
        return ['status 1: deps.py: name the folder of a build']
    if one['debug'] and checks:
        return ['a debug build is not what ships: its imports are not held to the list']
    if one['args'] == 'empty':
        return ['status 1: deps.py: no library bridge in ' + folder]
    if not one['processor']:
        number = {'windows': 0x1c0, 'linux': 3, 'macos': 12}[one['system']]
        return ['status 1: deps.py: %s is for a processor that PROCESSORS does not map: 0x%x' % (library, number)]
    reach['a library of ' + one['system']] += 1
    names = {name for _, name in one['found']}
    if not checks:
        return ['%-24s %-28s %s' % ('bridge', *pair) for pair in sorted((a.lower(), b) for a, b in one['found'])]
    if one['list'] != 'here':
        return ['status 1: deps.py: docs/extern/bridge.h.md ' + (
            'is not there' if one['list'] == 'gone' else 'has no block of text under ## The imports')]
    where, probed = one['system'] + '_' + one['processor'], one['parent'] != 'build'
    mine = {row for word, row in one['rows'] if word in WORDS[one['system']] + (where,)}
    free = sorted(name for name in names if not any(matches(row, name) for row in mine))
    idle = sorted(row for row in mine if not any(matches(row, name) for name in names))
    reach['an import with no row'] += bool(free)
    reach['a row with no import'] += bool(idle)
    reach['a build with probes'] += probed
    lines = ['an import on %s: %s is not in the list' % (where, name) for name in free if not probed]
    lines += ['an import on %s: %s is in the list, and nothing imports it' % (where, row) for row in idle]
    if lines:
        return lines + ['status 1: deps.py: the imports of the library and the list differ']
    reach['equal'] += 1
    return ['%d imports: %s' % (len(names), 'each one in the list is imported, beside what the probes add' if probed
                                else 'each is in the list, and each one in the list is imported')]


def judged(deps, tell, folder, one, reach):
    build = folder / one['parent'] / ('here-debug' if one['debug'] else 'here')
    build.mkdir(parents=True)
    end = SYSTEMS[one['system']][0]
    library = build / ('bridge.' + end)
    if one['args'] != 'empty':
        library.write_bytes({'windows': pe, 'linux': elf, 'macos': macho}[one['system']](one))
        if one['more'] and end == 'dll':
            (build / 'bridge.so').write_bytes(b'the second')
    (build / 'bridge.a').write_bytes(b'no library')
    deps.ROOT, deps.LIST = folder, folder / 'docs' / 'extern' / 'bridge.h.md'
    if one['list'] != 'gone':
        deps.LIST.parent.mkdir(parents=True)
        deps.LIST.write_text(document(one), encoding='utf-8')
    given = {'check first': ['--check', str(build)], 'none': [str(build)], 'no folder': ['--check'],
             'file': [str(library), '--check']}.get(
        one['args'], [str(build), '--check'])
    got, want = tell(deps.main, given), told(one, build.as_posix(), library.as_posix(), reach)
    return [] if got == want else ['it says %s, and the model has %s' % (got, want)]


RULES = {'libraries': ('tools/deps.py', drawn, judged, 120, (
    'a library of windows', 'a library of linux', 'a library of macos', 'an import with no row', 'a row with no import',
    'a build with probes', 'equal'), CUTS)}

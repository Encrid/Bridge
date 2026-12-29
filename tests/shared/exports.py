# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import re
import struct
import sys


def text_at(data, at):
    return data[at:data.index(b'\0', at)].decode('latin-1')


def elf_names(data):
    table, = struct.unpack_from('<Q', data, 0x28)
    size, count = struct.unpack_from('<HH', data, 0x3A)
    sections = [struct.unpack_from('<IIQQQQIIQQ', data, table + i * size)
        for i in range(count)]
    names = []
    for kind, offset, length, link, entry in ((s[1], s[4], s[5], s[6], s[9])
            for s in sections):
        if kind != 11:
            continue
        strings = sections[link][4]
        for k in range(length // entry):
            name, info, other, index = struct.unpack_from('<IBBH', data,
                offset + k * entry)
            if index and info >> 4 in (1, 2) and other & 3 == 0:
                names.append(text_at(data, strings + name))
    return names


def pe_names(data):
    head, = struct.unpack_from('<I', data, 0x3C)
    count, = struct.unpack_from('<H', data, head + 6)
    optional, = struct.unpack_from('<H', data, head + 20)
    magic, = struct.unpack_from('<H', data, head + 24)
    where, = struct.unpack_from('<I', data,
        head + 24 + (112 if magic == 0x20B else 96))
    sections = [struct.unpack_from('<IIII', data, head + 24 + optional
        + i * 40 + 8) for i in range(count)]

    def at(rva):
        for size, va, raw_size, raw in sections:
            if va <= rva < va + max(size, raw_size):
                return raw + rva - va
        raise ValueError('no section holds %x' % rva)

    if not where:
        return []
    table = at(where)
    count, = struct.unpack_from('<I', data, table + 24)
    list_at = at(struct.unpack_from('<I', data, table + 32)[0])
    return [text_at(data, at(struct.unpack_from('<I', data, list_at + 4 * i)
        [0])) for i in range(count)]


def exported(path):
    data = open(path, 'rb').read()
    if data[:4] == b'\x7fELF':
        names = elf_names(data)
    else:
        names = pe_names(data)
    return sorted(set(n for n in names if n[:1] != '_'))


def marked(macro, paths):
    found = set()
    for path in paths:
        text = re.sub(r'/\*.*?\*/', '', open(path).read(), flags=re.S)
        found.update(re.findall(r'\b%s\b[^;{(]*?\b(\w+)\s*\(' % macro, text))
    return sorted(found)


# Compares the exports of the library with the functions that the headers mark.
def main(library, macro, *headers):
    names, want = set(exported(library)), set(marked(macro, headers))
    for kind, odd in (('exported, not marked', names - want), ('marked, not exported', want - names)):
        print('%s: %d' % (kind, len(odd)))
        print('\n'.join(sorted(odd)))
    print('exports that the headers mark: %d' % len(names & want))


main(*sys.argv[1:])

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "rules.h"

static size_t get_room(int64_t len)
{
    size_t page = (size_t)sysconf(_SC_PAGESIZE);

    return (((size_t)len + page - 1) / page * page);
}

rules_bytes_t rules_guard(const uint8_t *at, int64_t len)
{
    size_t page = (size_t)sysconf(_SC_PAGESIZE);
    size_t room = get_room(len);
    uint8_t *base = mmap(nullptr, room + page, PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    rules_bytes_t b = { nullptr, len };

    if (base == MAP_FAILED)
        return (b);
    if (mprotect(base + room, page, PROT_NONE)) {
        munmap(base, room + page);
        return (b);
    }
    b.at = base + room - (size_t)len;
    memcpy(b.at, at, (size_t)len);
    return (b);
}

void rules_unguard(rules_bytes_t b)
{
    size_t room = get_room(b.len);

    if (b.at)
        munmap(b.at + b.len - room, room + (size_t)sysconf(_SC_PAGESIZE));
}

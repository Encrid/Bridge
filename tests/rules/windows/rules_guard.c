/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>
#include <windows.h>

#include "rules.h"

constexpr size_t PAGE = 65'536;

rules_bytes_t rules_guard(const uint8_t *at, int64_t len)
{
    size_t room = ((size_t)len + PAGE - 1) / PAGE * PAGE;
    uint8_t *base = VirtualAlloc(nullptr, room + PAGE, MEM_RESERVE,
        PAGE_NOACCESS);
    rules_bytes_t b = { nullptr, len };

    if (!base)
        return (b);
    if (room && !VirtualAlloc(base, room, MEM_COMMIT, PAGE_READWRITE)) {
        VirtualFree(base, 0, MEM_RELEASE);
        return (b);
    }
    b.at = base + room - (size_t)len;
    memcpy(b.at, at, (size_t)len);
    return (b);
}

void rules_unguard(rules_bytes_t b)
{
    size_t room = ((size_t)b.len + PAGE - 1) / PAGE * PAGE;

    if (b.at)
        VirtualFree(b.at + b.len - room, 0, MEM_RELEASE);
}

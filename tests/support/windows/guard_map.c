/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <windows.h>

#include "guard.h"

size_t guard_page(void)
{
    return (4096);
}

uint8_t *guard_map(size_t len)
{
    uint8_t *base = VirtualAlloc(nullptr, len + guard_page(), MEM_RESERVE,
        PAGE_NOACCESS);

    if (base && !VirtualAlloc(base, len, MEM_COMMIT, PAGE_READWRITE)) {
        VirtualFree(base, 0, MEM_RELEASE);
        return (nullptr);
    }
    return (base);
}

void guard_unmap(uint8_t *base, [[maybe_unused]] size_t len)
{
    VirtualFree(base, 0, MEM_RELEASE);
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <sys/mman.h>
#include <unistd.h>

#include "guard.h"

size_t guard_page(void)
{
    static size_t page;

    if (!page)
        page = (size_t)sysconf(_SC_PAGESIZE);
    return (page);
}

uint8_t *guard_map(size_t len)
{
    uint8_t *base = mmap(nullptr, len + guard_page(), PROT_NONE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (base == MAP_FAILED)
        return (nullptr);
    if (mprotect(base, len, PROT_READ | PROT_WRITE)) {
        munmap(base, len + guard_page());
        return (nullptr);
    }
    return (base);
}

void guard_unmap(uint8_t *base, size_t len)
{
    munmap(base, len + guard_page());
}

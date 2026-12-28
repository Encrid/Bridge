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
    return ((size_t)sysconf(_SC_PAGESIZE));
}

uint8_t *guard_map(size_t len, size_t has)
{
    uint8_t *base = mmap(nullptr, len + guard_page(), PROT_NONE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (base == MAP_FAILED)
        return (nullptr);
    if (mprotect(base, has, PROT_READ | PROT_WRITE)) {
        munmap(base, len + guard_page());
        return (nullptr);
    }
    return (base);
}

void guard_unmap(uint8_t *base, size_t len)
{
    munmap(base, len + guard_page());
}

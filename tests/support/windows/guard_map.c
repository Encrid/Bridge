/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>
#include <windows.h>

#include "guard.h"

/*
** The addresses that the heap gives out, 1 time each. A block takes the next
** ones, so 1 call of the system makes it and 1 call takes its pages away. No
** later block gets the addresses of a freed one. A block of GUARD_VAST bytes or
** more has addresses of its own, and its free gives them back.
*/
constexpr size_t ROOM = (size_t)1 << 44;

static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
static uint8_t *room;
static _Atomic size_t used;

size_t guard_page(void)
{
    return (4096);
}

static BOOL CALLBACK open_room([[maybe_unused]] INIT_ONCE *o,
    [[maybe_unused]] void *arg, [[maybe_unused]] void **out)
{
    room = VirtualAlloc(nullptr, ROOM, MEM_RESERVE, PAGE_NOACCESS);
    return (TRUE);
}

uint8_t *guard_map(size_t len, size_t has)
{
    uint8_t *base = nullptr;
    size_t at;

    if (len >= GUARD_VAST)
        base = VirtualAlloc(nullptr, len + guard_page(), MEM_RESERVE,
            PAGE_NOACCESS);
    if (len >= GUARD_VAST)
        return (base ? VirtualAlloc(base, has, MEM_COMMIT, PAGE_READWRITE)
            : nullptr);
    InitOnceExecuteOnce(&once, open_room, nullptr, nullptr);
    if (!room || len > ROOM / 2)
        return (nullptr);
    at = atomic_fetch_add(&used, len + guard_page());
    if (at > ROOM / 2)
        return (nullptr);
    return (VirtualAlloc(room + at, has, MEM_COMMIT, PAGE_READWRITE));
}

void guard_unmap(uint8_t *base, size_t len)
{
    if (len >= GUARD_VAST)
        VirtualFree(base, 0, MEM_RELEASE);
    else
        VirtualFree(base, len, MEM_DECOMMIT);
}
